#pragma once
#include "onnxruntime_cxx_api.h"
#include <vector>
#include <algorithm>

#pragma comment(lib, "onnxruntime.lib")

struct BoundingBox {
    float x, y, w, h, conf;
    int class_id;
};

class YoloEngine {
private:
    Ort::Env env;
    Ort::Session* session = nullptr;
    Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU);

    std::vector<float> input_tensor_values;
    int input_w = 640;
    int input_h = 640;

    // 记录最新嗅探到的架构状态
    int last_detected_arch = -1; // -1: 未知, 0: YOLOv8, 1: YOLOv5

public:
    YoloEngine() : env(ORT_LOGGING_LEVEL_WARNING, "YOLO") {}

    ~YoloEngine() {
        if (session) delete session;
    }

    bool IsLoaded() const {
        return session != nullptr;
    }

    int GetDetectedArch() const {
        return last_detected_arch;
    }

    bool Init(const wchar_t* model_path) {
        if (session) {
            delete session;
            session = nullptr;
        }

        Ort::SessionOptions options;
        options.SetIntraOpNumThreads(4);
        try {
            session = new Ort::Session(env, model_path, options);

            Ort::TypeInfo type_info = session->GetInputTypeInfo(0);
            auto tensor_info = type_info.GetTensorTypeAndShapeInfo();
            std::vector<int64_t> input_node_dims = tensor_info.GetShape();

            if (input_node_dims.size() >= 4) {
                input_h = input_node_dims[2];
                input_w = input_node_dims[3];
            }
            if (input_h <= 0) input_h = 320;
            if (input_w <= 0) input_w = 320;

            input_tensor_values.resize(1 * 3 * input_w * input_h);
            return true;
        }
        catch (...) {
            return false;
        }
    }

    // 【升级】：删除了手动的 model_type，全面采用全自动嗅探
    BoundingBox Infer(uint8_t* bgra_buffer, int orig_w, int orig_h, float conf_threshold, int target_class) {
        BoundingBox best_box = { 0, 0, 0, 0, 0, -1 };
        if (!session || orig_w <= 0 || orig_h <= 0) return best_box;

        for (int y = 0; y < input_h; ++y) {
            for (int x = 0; x < input_w; ++x) {
                int srcX = x * orig_w / input_w;
                int srcY = y * orig_h / input_h;

                if (srcX >= orig_w) srcX = orig_w - 1;
                if (srcY >= orig_h) srcY = orig_h - 1;

                int idx = (srcY * orig_w + srcX) * 4;
                input_tensor_values[0 * input_w * input_h + y * input_w + x] = bgra_buffer[idx + 2] / 255.0f;
                input_tensor_values[1 * input_w * input_h + y * input_w + x] = bgra_buffer[idx + 1] / 255.0f;
                input_tensor_values[2 * input_w * input_h + y * input_w + x] = bgra_buffer[idx + 0] / 255.0f;
            }
        }

        std::vector<int64_t> input_shape = { 1, 3, input_w, input_h };
        auto input_tensor = Ort::Value::CreateTensor<float>(memory_info, input_tensor_values.data(), input_tensor_values.size(), input_shape.data(), input_shape.size());

        const char* input_names[] = { "images" };
        const char* output_names[] = { "output0" };

        auto output_tensors = session->Run(Ort::RunOptions{ nullptr }, input_names, &input_tensor, 1, output_names, 1);
        float* out_data = output_tensors[0].GetTensorMutableData<float>();
        auto shape = output_tensors[0].GetTensorTypeAndShapeInfo().GetShape();

        int dim1 = shape[1];
        int dim2 = shape[2];
        int dimensions, elements;
        bool isTransposed = false;

        if (dim1 < dim2) {
            dimensions = dim1;
            elements = dim2;
            isTransposed = false;
        }
        else {
            dimensions = dim2;
            elements = dim1;
            isTransposed = true;
        }

        // 【自动嗅探逻辑】：通过张量面积，反推模型的真实架构
        if (elements == 2100 || elements == 8400 || elements == 33600) {
            last_detected_arch = 0; // 无锚框结构 -> YOLOv8/v9
        }
        else if (elements == 6300 || elements == 25200 || elements == 100800) {
            last_detected_arch = 1; // 三锚框结构 -> YOLOv5/v7
        }

        for (int i = 0; i < elements; ++i) {
            float max_cls_conf = 0.0f;
            int best_class = -1;

            // 自动路由到正确的解析分支
            if (last_detected_arch == 0) {
                if (target_class != -1) {
                    if (4 + target_class < dimensions) {
                        max_cls_conf = isTransposed ? out_data[i * dimensions + 4 + target_class] : out_data[(4 + target_class) * elements + i];
                        best_class = target_class;
                    }
                }
                else {
                    for (int c = 4; c < dimensions; ++c) {
                        float conf = isTransposed ? out_data[i * dimensions + c] : out_data[c * elements + i];
                        if (conf > max_cls_conf) { max_cls_conf = conf; best_class = c - 4; }
                    }
                }
            }
            else {
                float obj_conf = isTransposed ? out_data[i * dimensions + 4] : out_data[4 * elements + i];
                if (target_class != -1) {
                    if (5 + target_class < dimensions) {
                        float cls_conf = isTransposed ? out_data[i * dimensions + 5 + target_class] : out_data[(5 + target_class) * elements + i];
                        max_cls_conf = obj_conf * cls_conf;
                        best_class = target_class;
                    }
                }
                else {
                    for (int c = 5; c < dimensions; ++c) {
                        float cls_conf = isTransposed ? out_data[i * dimensions + c] : out_data[c * elements + i];
                        float final_conf = obj_conf * cls_conf;
                        if (final_conf > max_cls_conf) { max_cls_conf = final_conf; best_class = c - 5; }
                    }
                }
            }

            if (max_cls_conf >= conf_threshold) {
                if (max_cls_conf > best_box.conf) {
                    best_box.conf = max_cls_conf;
                    best_box.class_id = best_class;

                    float bx = isTransposed ? out_data[i * dimensions + 0] : out_data[0 * elements + i];
                    float by = isTransposed ? out_data[i * dimensions + 1] : out_data[1 * elements + i];
                    float bw = isTransposed ? out_data[i * dimensions + 2] : out_data[2 * elements + i];
                    float bh = isTransposed ? out_data[i * dimensions + 3] : out_data[3 * elements + i];

                    best_box.x = bx / (float)input_w;
                    best_box.y = by / (float)input_h;
                    best_box.w = bw / (float)input_w;
                    best_box.h = bh / (float)input_h;
                }
            }
        }
        return best_box;
    }
};