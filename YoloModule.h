#pragma once
#include "UIModule.h"
#include <cstdint>
#include <vector>
#include <string>
#include "YoloEngine.hpp" 

class YoloModule : public UIModule {
public:
    std::string GetModuleName() const override;
    void Init() override;
    void Draw(ID3D11Device* pd3dDevice) override;
    void Release() override;

private:
    void* spoutInst = nullptr;
    char senderName[256];
    unsigned int sWidth, sHeight;

    ID3D11Texture2D* pLocalTexture = nullptr;
    ID3D11ShaderResourceView* pView = nullptr;
    uint8_t* cpu_buffer = nullptr;
    float confThreshold = 0.45f;

    YoloEngine* engine = nullptr;
    BoundingBox current_target = { 0 };

    std::vector<std::string> modelList;
    int selectedModelIndex = 0;
    bool isModelLoaded = false;
    char loadStatus[256] = u8"(Œ¥º”‘ÿ)";

    int targetClass = -1;

    void RefreshModelList();
};