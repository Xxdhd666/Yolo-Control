#include "SandboxModule.h"

void SandboxModule::Draw(ID3D11Device* pd3dDevice) {
    if (!inCanvasMode) {
        // 一级模式，只显示采样按钮
        if (ImGui::Button(u8"开始采样", ImVec2(200, 45))) {
            inCanvasMode = true;
            recorder.StartRecording();
            lastMousePos = ImGui::GetIO().MousePos;
        }
        ImGui::Text(u8"点击按钮进入采样模式");
    }
    else {
        // 二级模式，进入画布采样
        DrawCanvas();

        ImGui::Spacing();
        if (ImGui::Button(u8"退出采样", ImVec2(200, 45))) {
            inCanvasMode = false;
            recorder.StopRecording();
        }
    }
}

void SandboxModule::DrawCanvas() {
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    // 背景画布
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), IM_COL32(15, 17, 21, 255));

    // 网格，严格在画布内
    float step = 40.0f;
    for (float x = 0; x < canvasSize.x; x += step)
        drawList->AddLine(ImVec2(canvasPos.x + x, canvasPos.y), ImVec2(canvasPos.x + x, canvasPos.y + canvasSize.y), IM_COL32(255, 255, 255, 12));
    for (float y = 0; y < canvasSize.y; y += step)
        drawList->AddLine(ImVec2(canvasPos.x, canvasPos.y + y), ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + y), IM_COL32(255, 255, 255, 12));

    // 鼠标采样，只在画布内
    ImVec2 mousePos = ImGui::GetIO().MousePos;
    if (ImGui::IsMouseHoveringRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y)) && ImGui::IsMouseDown(0)) {
        float dx = mousePos.x - lastMousePos.x;
        float dy = mousePos.y - lastMousePos.y;
        recorder.AddFrame(ImGui::GetTime(), mousePos.x - canvasPos.x, mousePos.y - canvasPos.y, dx, dy);
        lastMousePos = mousePos;
    }

    // 绘制轨迹
    const auto& frames = recorder.GetFrames();
    for (size_t i = 1; i < frames.size(); ++i) {
        const auto& a = frames[i - 1];
        const auto& b = frames[i];
        drawList->AddLine(ImVec2(canvasPos.x + a.x, canvasPos.y + a.y), ImVec2(canvasPos.x + b.x, canvasPos.y + b.y), IM_COL32(120, 170, 255, 180), 1.8f);
    }

    ImGui::Dummy(canvasSize);
}
