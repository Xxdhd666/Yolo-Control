#pragma once
#include "UIModule.h"
#include "MouseRecorder.h"
#include <string>
#include <d3d11.h>
#include "imgui.h"

class SandboxModule : public UIModule {
public:
    SandboxModule() : inCanvasMode(false) {}
    ~SandboxModule() override = default;

    void Init() override {}
    void Release() override {}
    void Draw(ID3D11Device* pd3dDevice) override;

    std::string GetModuleName() const override { return u8"¹ì¼£²ÉÑùÆ÷"; }

private:
    void DrawCanvas();

    MouseRecorder recorder;
    bool inCanvasMode;
    ImVec2 lastMousePos;
};
