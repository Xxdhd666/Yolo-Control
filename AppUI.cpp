#include "AppUI.h"
#include "YoloModule.h"
#include "HardwareModule.h"
#include "SandboxModule.h"
// 布局常量
const float TOP_BAR_HEIGHT = 44.0f;
const float SIDEBAR_WIDTH = 210.0f;
const float GAP = 14.0f;

AppUI::AppUI() {
    modules.push_back(new YoloModule());
    modules.push_back(new SandboxModule());
    modules.push_back(new HardwareModule());
}

AppUI::~AppUI() {
    for (auto module : modules) delete module;
}

void AppUI::Init() {
    for (auto module : modules) module->Init();
}

void AppUI::ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding = 0.0f;
    style.ChildRounding = 14.0f;
    style.FrameRounding = 8.0f;
    style.WindowPadding = ImVec2(0, 0);
    style.ChildBorderSize = 0.0f;

    if (current_theme == 0) {
        theme.BgDeep = ImVec4(0.04f, 0.04f, 0.05f, 1.0f);
        theme.BgSidebar = ImVec4(0.09f, 0.09f, 0.11f, 0.92f);
        theme.BgContent = ImVec4(0.12f, 0.12f, 0.15f, 0.95f);
        theme.Accent = ImVec4(0.48f, 0.42f, 0.96f, 1.0f);
        theme.TextMain = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
        theme.TextDim = ImVec4(0.55f, 0.55f, 0.60f, 1.0f);
        theme.ShadowCol = IM_COL32(0, 0, 0, 80);
        ImGui::StyleColorsDark();
    }
    else if (current_theme == 1) {
        theme.BgDeep = ImVec4(0.92f, 0.92f, 0.96f, 1.0f);
        theme.BgSidebar = ImVec4(0.98f, 0.98f, 1.00f, 0.85f);
        theme.BgContent = ImVec4(1.00f, 1.00f, 1.00f, 0.95f);
        theme.Accent = ImVec4(0.00f, 0.48f, 1.00f, 1.0f);
        theme.TextMain = ImVec4(0.10f, 0.10f, 0.12f, 1.0f);
        theme.TextDim = ImVec4(0.45f, 0.45f, 0.50f, 1.0f);
        theme.ShadowCol = IM_COL32(100, 110, 130, 30);
        ImGui::StyleColorsLight();
    }
    else if (current_theme == 2) {
        theme.BgDeep = ImVec4(0.157f, 0.0f, 0.867f, 1.0f);
        theme.BgSidebar = ImVec4(0.10f, 0.0f, 0.65f, 0.85f);
        theme.BgContent = ImVec4(0.996f, 0.0f, 0.0f, 0.95f);
        theme.Accent = ImVec4(1.00f, 0.92f, 0.00f, 1.0f);
        theme.TextMain = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
        theme.TextDim = ImVec4(1.00f, 1.00f, 1.00f, 0.75f);
        theme.ShadowCol = IM_COL32(0, 0, 0, 100);
        ImGui::StyleColorsDark();
    }
}

void AppUI::Draw(HWND hwnd, ID3D11Device* pd3dDevice, int appWidth, int appHeight, bool& done) {
    ApplyTheme();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2((float)appWidth, (float)appHeight));

    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme.BgDeep);
    ImGui::Begin("MainShell", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);
    ImGui::PopStyleColor();

    ImDrawList* main_draw = ImGui::GetWindowDrawList();

    // ==========================================
    // 1. 顶栏 (TopBar)
    // ==========================================
    ImGui::SetCursorPos(ImVec2(GAP, GAP));
    main_draw->AddRectFilled(ImVec2(GAP + 4, GAP + 4), ImVec2(appWidth - GAP + 4, GAP + TOP_BAR_HEIGHT + 4), theme.ShadowCol, 16.0f);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, theme.BgSidebar);
    ImGui::BeginChild("TopCard", ImVec2(appWidth - GAP * 2, TOP_BAR_HEIGHT), true, ImGuiWindowFlags_NoScrollbar);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    draw_list->AddRect(p, ImVec2(p.x + appWidth - GAP * 2, p.y + TOP_BAR_HEIGHT), IM_COL32(255, 255, 255, 20), 16.0f, 0, 1.2f);

    ImGui::SetCursorPos(ImVec2(24, 13));
    ImGui::TextColored(theme.Accent, u8"信心大坏蛋"); ImGui::SameLine();
    ImGui::TextColored(theme.TextDim, u8"|  定制工作台");

    ImGui::SetCursorPos(ImVec2(appWidth - GAP * 2 - 95, 7));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(theme.Accent.x, theme.Accent.y, theme.Accent.z, 0.25f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(theme.Accent.x, theme.Accent.y, theme.Accent.z, 0.5f));

    if (ImGui::Button(u8"一", ImVec2(38, 30))) ::ShowWindow(hwnd, SW_MINIMIZE);
    ImGui::SameLine(0, 8);

    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.9f, 0.2f, 0.2f, 0.6f));
    if (ImGui::Button("X", ImVec2(38, 30))) done = true;
    ImGui::PopStyleColor(4);

    ImGui::EndChild();
    ImGui::PopStyleColor();

    // ==========================================
    // 2. 侧边栏 (Sidebar) - 无竖线，文字绝对居中
    // ==========================================
    float sidebar_y = TOP_BAR_HEIGHT + GAP * 2;
    ImGui::SetCursorPos(ImVec2(GAP, sidebar_y));
    main_draw->AddRectFilled(ImVec2(GAP + 3, sidebar_y + 3), ImVec2(GAP + SIDEBAR_WIDTH + 3, appHeight - GAP + 3), theme.ShadowCol, 16.0f);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, theme.BgSidebar);
    ImGui::BeginChild("SidebarCard", ImVec2(SIDEBAR_WIDTH, appHeight - sidebar_y - GAP), true);

    ImGui::Dummy(ImVec2(0, 12));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 8.0f));

    float btn_w = SIDEBAR_WIDTH - 36.0f;
    float btn_h = 42.0f;
    float center_x = (SIDEBAR_WIDTH - btn_w) * 0.5f;

    for (int i = 0; i <= (int)modules.size(); ++i) {
        bool selected = (selected_menu == i);
        std::string name = (i < modules.size()) ? modules[i]->GetModuleName() : u8"系统设置";

        // 【核心排错】：自动把模块名字开头的多余空格修剪掉，防止居中算法算歪
        size_t first_non_space = name.find_first_not_of(" ");
        if (first_non_space != std::string::npos) {
            name = name.substr(first_non_space);
        }

        ImGui::PushID(i);

        ImGui::SetCursorPosX(center_x);
        ImVec2 cur_p = ImGui::GetCursorScreenPos();
        ImDrawList* s_draw = ImGui::GetWindowDrawList();

        if (ImGui::InvisibleButton("item", ImVec2(btn_w, btn_h))) selected_menu = i;
        bool hovered = ImGui::IsItemHovered();

        // 背景胶囊色块
        ImU32 col = selected ? ImGui::GetColorU32(theme.Accent) :
            hovered ? ImGui::GetColorU32(ImVec4(theme.Accent.x, theme.Accent.y, theme.Accent.z, 0.15f)) : 0;

        if (col != 0) {
            s_draw->AddRectFilled(cur_p, ImVec2(cur_p.x + btn_w, cur_p.y + btn_h), col, 10.0f);
        }

        // 【双向绝对居中算法】：彻底干掉指示竖线，让文字位于胶囊最中心
        ImVec2 textSize = ImGui::CalcTextSize(name.c_str());
        float text_x = cur_p.x + (btn_w - textSize.x) * 0.5f; // 水平绝对居中
        float text_y = cur_p.y + (btn_h - textSize.y) * 0.5f; // 垂直绝对居中

        s_draw->AddText(ImVec2(text_x, text_y),
            selected ? ImGui::GetColorU32(theme.TextMain) : ImGui::GetColorU32(theme.TextDim),
            name.c_str());

        ImGui::PopID();
    }
    ImGui::PopStyleVar();

    ImGui::EndChild();
    ImGui::PopStyleColor();

    // ==========================================
    // 3. 内容区 (Content Area)
    // ==========================================
    float content_x = SIDEBAR_WIDTH + GAP * 2;
    ImGui::SetCursorPos(ImVec2(content_x, sidebar_y));
    main_draw->AddRectFilled(ImVec2(content_x + 5, sidebar_y + 5), ImVec2(appWidth - GAP + 5, appHeight - GAP + 5), theme.ShadowCol, 16.0f);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, theme.BgContent);
    ImGui::BeginChild("ContentCard", ImVec2(appWidth - content_x - GAP, appHeight - sidebar_y - GAP), true);

    ImDrawList* c_draw = ImGui::GetWindowDrawList();
    ImVec2 cp = ImGui::GetCursorScreenPos();
    c_draw->AddRect(cp, ImVec2(cp.x + appWidth - content_x - GAP, cp.y + appHeight - sidebar_y - GAP), IM_COL32(255, 255, 255, 15), 16.0f, 0, 1.0f);

    ImGui::Indent(30.0f); ImGui::Dummy(ImVec2(0, 30));

    if (selected_menu < modules.size()) {
        modules[selected_menu]->Draw(pd3dDevice);
    }
    else {
        DrawSystemSettings();
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::End();
}

void AppUI::DrawSystemSettings() {
    ImGui::TextColored(theme.Accent, u8"■ 主题选择");
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Selectable(u8" 幽灵暗黑 (Ghostly Deep)", current_theme == 0)) { current_theme = 0; }
    if (ImGui::Selectable(u8" 纯白办公 (Clear Office)", current_theme == 1)) { current_theme = 1; }
    if (ImGui::Selectable(u8" 极客反差 (Hyper Contrast)", current_theme == 2)) { current_theme = 2; }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled(u8"架构状态: 设计 UI 后再慢慢添加功能");
}

void AppUI::Release() {
    for (auto m : modules) m->Release();
}