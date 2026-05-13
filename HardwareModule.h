#pragma once
#include "UIModule.h"
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <windows.h> // 引入 Windows 底层类型

class HardwareModule : public UIModule {
public:
    std::string GetModuleName() const override;
    void Init() override;
    void Draw(ID3D11Device* pd3dDevice) override;
    void Release() override;

private:
    int boardType = 0;
    int comPortNum = 3;

    // 【新增】：波特率选择
    int baudRateIdx = 1;

    char firmwarePath[512] = "";

    std::string consoleOutput = "";
    std::mutex consoleMutex;
    bool isFlashing = false;

    // 【新增】：串口监视器核心变量
    std::atomic<bool> isMonitoring{ false };
    HANDLE hSerial = INVALID_HANDLE_VALUE;

    void StartFlashing();
    void AppendConsole(const std::string& text);
    void ExportLog();

    // 【新增】：串口通信核心函数
    void StartSerialMonitor();
    void StopSerialMonitor();
};