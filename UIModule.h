#pragma once
#include "imgui.h"
#include <d3d11.h>
#include <string>

// 所有 UI 模块的基类（接口）
class UIModule {
public:
    virtual ~UIModule() = default;

    // 获取模块在侧边栏显示的名称
    virtual std::string GetModuleName() const = 0;

    // 模块初始化逻辑（分配内存、连接资源等）
    virtual void Init() {}

    // 模块的核心绘制逻辑（由主框架在每一帧调用）
    virtual void Draw(ID3D11Device* pd3dDevice) = 0;

    // 模块清理逻辑（释放显存、断开连接等）
    virtual void Release() {}
};

