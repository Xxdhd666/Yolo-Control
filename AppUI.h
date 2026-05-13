#pragma once
#include "imgui.h"
#include <windows.h>
#include <d3d11.h>
#include <vector>
#include <string>
#include "UIModule.h"

class AppUI {
public:
    AppUI();
    ~AppUI();

    void Init();
    void Draw(HWND hwnd, ID3D11Device* pd3dDevice, int appWidth, int appHeight, bool& done);
    void Release();

private:
    int current_theme = 0;
    int selected_menu = 0;
    std::vector<UIModule*> modules;

    struct ThemeColors {
        ImVec4 BgDeep;
        ImVec4 BgSidebar;
        ImVec4 BgContent;
        ImVec4 Accent;
        ImVec4 TextMain;
        ImVec4 TextDim;
        ImU32  ShadowCol;
    } theme;

    void ApplyTheme();
    void DrawSystemSettings();
};