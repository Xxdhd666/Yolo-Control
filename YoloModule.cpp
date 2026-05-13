#include "YoloModule.h"
#include "SpoutLibrary.h"
#include <stdlib.h>
#include <filesystem>
#include <string> // 引入字符串库用于动态生成列表
#pragma comment(lib, "SpoutLibrary.lib")

namespace fs = std::filesystem;

std::string YoloModule::GetModuleName() const {
    return u8"YOLO 视觉";
}

void YoloModule::RefreshModelList() {
    modelList.clear();
    modelList.push_back(u8"--- 禁用视觉核心 ---");
    try {
        for (const auto& entry : fs::directory_iterator(fs::current_path())) {
            if (entry.path().extension() == ".onnx") {
                modelList.push_back(entry.path().filename().string());
            }
        }
    }
    catch (...) {}
}

void YoloModule::Init() {
    strcpy_s(senderName, "OBS");
    sWidth = 0; sHeight = 0;
    pLocalTexture = nullptr;
    pView = nullptr;
    cpu_buffer = nullptr;
    spoutInst = GetSpout();
    engine = new YoloEngine();
    RefreshModelList();
}

void YoloModule::Draw(ID3D11Device* pd3dDevice) {
    ImGui::TextDisabled(u8"视觉引擎运行状态面板");
    ImGui::SameLine(ImGui::GetWindowWidth() - 180);
    ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), u8"UI 帧率: %.1f FPS", ImGui::GetIO().Framerate);
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::BeginTable("YoloLayout", 2, ImGuiTableFlags_None)) {
        ImGui::TableSetupColumn("Canvas", ImGuiTableColumnFlags_WidthFixed, 320.0f);
        ImGui::TableSetupColumn("Settings", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::BeginChild("CanvasFrame", ImVec2(320, 320), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        SPOUTLIBRARY* spout = (SPOUTLIBRARY*)spoutInst;
        bool has_frame = false;
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();

        if (spout && senderName[0] != '\0') {
            unsigned int w = 320, h = 320;
            if (spout->CreateReceiver(senderName, w, h)) {
                sWidth = w;
                sHeight = h;
                if (w > 0 && h > 0) {
                    static unsigned int lastW = 0, lastH = 0;
                    if (!pLocalTexture || lastW != w || lastH != h) {
                        if (pView) { pView->Release(); pView = nullptr; }
                        if (pLocalTexture) { pLocalTexture->Release(); pLocalTexture = nullptr; }
                        if (cpu_buffer) { delete[] cpu_buffer; cpu_buffer = nullptr; }

                        cpu_buffer = new uint8_t[w * h * 4];
                        D3D11_TEXTURE2D_DESC desc;
                        ZeroMemory(&desc, sizeof(desc));
                        desc.Width = w; desc.Height = h;
                        desc.MipLevels = 1; desc.ArraySize = 1;
                        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
                        desc.SampleDesc.Count = 1;
                        desc.Usage = D3D11_USAGE_DYNAMIC;
                        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
                        pd3dDevice->CreateTexture2D(&desc, nullptr, &pLocalTexture);
                        if (pLocalTexture) { pd3dDevice->CreateShaderResourceView(pLocalTexture, nullptr, &pView); }
                        lastW = w; lastH = h;
                    }

                    if (spout->ReceiveImage(cpu_buffer, 0x80E1, false, 0)) {

                        if (engine && engine->IsLoaded()) {
                            current_target = engine->Infer(cpu_buffer, w, h, confThreshold, targetClass);
                        }
                        else {
                            current_target = { 0 };
                        }

                        for (unsigned int i = 0; i < w * h; i++) {
                            uint8_t b = cpu_buffer[i * 4];
                            uint8_t r = cpu_buffer[i * 4 + 2];
                            cpu_buffer[i * 4] = r;
                            cpu_buffer[i * 4 + 2] = b;
                            cpu_buffer[i * 4 + 3] = 255;
                        }

                        if (pLocalTexture) {
                            ID3D11DeviceContext* pContext = nullptr;
                            pd3dDevice->GetImmediateContext(&pContext);
                            if (pContext) {
                                D3D11_MAPPED_SUBRESOURCE mapped;
                                if (SUCCEEDED(pContext->Map(pLocalTexture, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                                    for (unsigned int r = 0; r < h; r++) {
                                        memcpy((uint8_t*)mapped.pData + r * mapped.RowPitch, cpu_buffer + r * w * 4, w * 4);
                                    }
                                    pContext->Unmap(pLocalTexture, 0);
                                }
                                pContext->Release();
                            }
                        }

                        if (pView) {
                            ImGui::Image((void*)pView, ImVec2(320, 320));
                            has_frame = true;

                            if (current_target.conf > 0) {
                                ImDrawList* draw_list = ImGui::GetWindowDrawList();

                                float cx = canvas_pos.x + current_target.x * 320.0f;
                                float cy = canvas_pos.y + current_target.y * 320.0f;
                                float cw = current_target.w * 320.0f;
                                float ch = current_target.h * 320.0f;

                                float left = cx - cw / 2.0f;
                                float top = cy - ch / 2.0f;
                                float right = cx + cw / 2.0f;
                                float bottom = cy + ch / 2.0f;

                                ImU32 box_col = (current_target.class_id == 0) ? IM_COL32(255, 0, 0, 255) : IM_COL32(255, 165, 0, 255);
                                draw_list->AddRect(ImVec2(left, top), ImVec2(right, bottom), box_col, 0.0f, 0, 2.0f);

                                char conf_text[64];
                                sprintf_s(conf_text, "[ID:%d] %.0f%%", current_target.class_id, current_target.conf * 100);
                                draw_list->AddText(ImVec2(left, top - 18), IM_COL32(0, 255, 0, 255), conf_text);
                            }
                        }
                    }
                }
            }
        }

        if (!has_frame) {
            ImVec2 textSize = ImGui::CalcTextSize(u8"NO SIGNAL");
            ImGui::SetCursorPos(ImVec2((320 - textSize.x) * 0.5f, (320 - textSize.y) * 0.5f));
            ImGui::TextColored(ImVec4(0.8f, 0.3f, 0.3f, 1.0f), u8"NO SIGNAL");
            sWidth = 0; sHeight = 0;
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();

        ImGui::TableSetColumnIndex(1);
        ImGui::Indent(15.0f);

        ImGui::TextColored(ImVec4(0.66f, 0.33f, 0.97f, 1.0f), u8"■ 神经网络内核");
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), u8"选择模型");

        if (ImGui::Button(u8"刷新", ImVec2(45, 0))) {
            RefreshModelList();
            selectedModelIndex = 0;
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##ModelCombo", modelList[selectedModelIndex].c_str())) {
            for (int i = 0; i < modelList.size(); i++) {
                bool is_selected = (selectedModelIndex == i);
                if (ImGui::Selectable(modelList[i].c_str(), is_selected)) selectedModelIndex = i;
                if (is_selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::Spacing();
        if (ImGui::Button(u8"应用此模型设置", ImVec2(-1.0f, 35))) {
            if (selectedModelIndex == 0) {
                engine->Init(L"");
                isModelLoaded = false;
                strcpy_s(loadStatus, u8"视觉核心已卸载");
            }
            else {
                strcpy_s(loadStatus, u8"正在装载大脑...");
                std::string modelName = modelList[selectedModelIndex];
                wchar_t wModelPath[512];
                size_t outSize;
                mbstowcs_s(&outSize, wModelPath, 512, modelName.c_str(), _TRUNCATE);

                if (engine->Init(wModelPath)) {
                    isModelLoaded = true;
                    strcpy_s(loadStatus, u8"加载成功！目标检索中...");
                }
                else {
                    isModelLoaded = false;
                    strcpy_s(loadStatus, u8"加载失败：模型损坏");
                }
            }
        }

        if (isModelLoaded) {
            ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), u8"状态: %s", loadStatus);
        }
        else {
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), u8"状态: %s", loadStatus);
        }

        ImGui::Spacing();
        if (engine && engine->IsLoaded()) {
            int arch = engine->GetDetectedArch();
            const char* arch_str = u8"扫描数据矩阵中...";
            if (arch == 0) arch_str = u8"YOLOv8 / v9 (锚点游离态)";
            else if (arch == 1) arch_str = u8"YOLOv5 / v7 (网格拘束态)";
            ImGui::TextColored(ImVec4(0.0f, 0.8f, 1.0f, 1.0f), u8"结构雷达: %s", arch_str);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // 【动态突破 80 分类】：支持官方 COCO 数据集的全量雷达
        ImGui::TextColored(ImVec4(0.66f, 0.33f, 0.97f, 1.0f), u8"■ 目标雷达过滤");
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), u8"只追踪特定部位 (支持80全量分类)");

        std::string preview_text = (targetClass == -1) ? u8"全捕获 (最高置信度)" : (std::string(u8"锁定 ID: ") + std::to_string(targetClass));
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##ClassFilter", preview_text.c_str())) {

            bool select_all = (targetClass == -1);
            if (ImGui::Selectable(u8"全捕获 (最高置信度)", select_all)) targetClass = -1;
            if (select_all) ImGui::SetItemDefaultFocus();

            // 动态生成 0~79 的官方分类列表
            for (int n = 0; n < 80; n++) {
                std::string label = std::string(u8"锁定 ID: ") + std::to_string(n);
                bool is_selected = (targetClass == n);
                if (ImGui::Selectable(label.c_str(), is_selected)) targetClass = n;
                if (is_selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.66f, 0.33f, 0.97f, 1.0f), u8"■ 信号源配置");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputText(u8" 接收通道", senderName, 256);

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.66f, 0.33f, 0.97f, 1.0f), u8"■ 识别阈值");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::SliderFloat(u8" 置信度", &confThreshold, 0.1f, 1.0f, "%.2f");

        ImGui::Unindent(15.0f);
        ImGui::EndTable();
    }
}

void YoloModule::Release() {
    SPOUTLIBRARY* spout = (SPOUTLIBRARY*)spoutInst;
    if (spout) { spout->Release(); spoutInst = nullptr; }
    if (pView) { pView->Release(); pView = nullptr; }
    if (pLocalTexture) { pLocalTexture->Release(); pLocalTexture = nullptr; }
    if (cpu_buffer) { delete[] cpu_buffer; cpu_buffer = nullptr; }
    if (engine) { delete engine; engine = nullptr; }
}