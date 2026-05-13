#include "HardwareModule.h"
#include <stdio.h>
#include <windows.h>  
#include <commdlg.h>  
#include <fstream>
#include <vector>

std::string HardwareModule::GetModuleName() const {
    return u8"硬件控制";
}

void HardwareModule::Init() {
    AppendConsole(u8"[系统] 战术硬件控制中心已上线。\n");
    AppendConsole(u8"[系统] 准备就绪，等待下发固件...\n");
}

void HardwareModule::AppendConsole(const std::string& text) {
    std::lock_guard<std::mutex> lock(consoleMutex);

    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        if (c == '\r') {
            if (i + 1 < text.length() && text[i + 1] == '\n') {
                continue;
            }
            auto pos = consoleOutput.find_last_of('\n');
            if (pos != std::string::npos) {
                consoleOutput.erase(pos + 1);
            }
            else {
                consoleOutput.clear();
            }
        }
        else if (c != '\0') {
            consoleOutput += c;
        }
    }
}

void HardwareModule::ExportLog() {
    std::lock_guard<std::mutex> lock(consoleMutex);

    int wsize = MultiByteToWideChar(CP_UTF8, 0, consoleOutput.c_str(), (int)consoleOutput.length(), NULL, 0);
    std::wstring wbuf(wsize, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, consoleOutput.c_str(), (int)consoleOutput.length(), &wbuf[0], wsize);

    int asize = WideCharToMultiByte(CP_ACP, 0, wbuf.data(), wsize, NULL, 0, NULL, NULL);
    std::string ansiOutput(asize, '\0');
    WideCharToMultiByte(CP_ACP, 0, wbuf.data(), wsize, &ansiOutput[0], asize, NULL, NULL);

    std::ofstream outFile("hardware_run_log.txt", std::ios::binary);
    if (outFile.is_open()) {
        outFile.write(ansiOutput.data(), asize);
        outFile.close();

        consoleOutput += u8"\n[系统] 日志已成功保存至 hardware_run_log.txt！\n";
        ShellExecuteA(NULL, "open", "hardware_run_log.txt", NULL, NULL, SW_SHOWNORMAL);
    }
    else {
        consoleOutput += u8"\n[致命错误] 无法生成日志文件，请检查文件夹权限！\n";
    }
}

void HardwareModule::StopSerialMonitor() {
    if (isMonitoring) {
        isMonitoring = false;
        if (hSerial != INVALID_HANDLE_VALUE) {
            CloseHandle(hSerial);
            hSerial = INVALID_HANDLE_VALUE;
        }
        AppendConsole(u8"\n[系统] 串口监视器已断开。\n");
    }
}

void HardwareModule::StartSerialMonitor() {
    std::string portName = "\\\\.\\COM" + std::to_string(comPortNum);

    hSerial = CreateFileA(portName.c_str(), GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hSerial == INVALID_HANDLE_VALUE) {
        AppendConsole(u8"\n[致命错误] 无法打开 COM" + std::to_string(comPortNum) + u8"！端口可能不存在或被占用。\n");
        isMonitoring = false;
        return;
    }

    DCB dcbSerialParams = { 0 };
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    GetCommState(hSerial, &dcbSerialParams);

    int baudRates[] = { 9600, 115200, 460800 };
    dcbSerialParams.BaudRate = baudRates[baudRateIdx];
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;
    SetCommState(hSerial, &dcbSerialParams);

    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 20;
    timeouts.ReadTotalTimeoutConstant = 20;
    timeouts.ReadTotalTimeoutMultiplier = 5;
    SetCommTimeouts(hSerial, &timeouts);

    AppendConsole(u8"\n[系统] 串口监听已启动 (波特率 " + std::to_string(baudRates[baudRateIdx]) + u8")... 随时捕获报文。\n");
    AppendConsole(u8"------------------------------------\n");

    char buffer[256];
    DWORD bytesRead;

    while (isMonitoring) {
        if (ReadFile(hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
            buffer[bytesRead] = '\0';
            AppendConsole(buffer);
        }
    }

    if (hSerial != INVALID_HANDLE_VALUE) {
        CloseHandle(hSerial);
        hSerial = INVALID_HANDLE_VALUE;
    }
}

void HardwareModule::StartFlashing() {
    if (isMonitoring) {
        StopSerialMonitor();
        AppendConsole(u8"[系统] 已自动暂停串口监视器以腾出通信通道。\n");
    }

    isFlashing = true;
    AppendConsole(u8"\n====================================\n");
    AppendConsole(u8"[任务] 启动物理层重写协议 (静默模式)...\n");

    std::string portStr = "COM" + std::to_string(comPortNum);
    std::string cmd;

    if (boardType == 0) {
        cmd = std::string("esptool.exe --port ") + portStr + " --baud 460800 write_flash 0x10000 \"" + firmwarePath + "\"";
    }
    else {
        cmd = std::string("avrdude.exe -v -patmega32u4 -cavr109 -P") + portStr + " -b57600 -D -Uflash:w:\"" + firmwarePath + "\":i 2>&1";
    }

    AppendConsole(u8"[系统] 执行底层命令: " + cmd + "\n\n");

    SECURITY_ATTRIBUTES saAttr;
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;

    HANDLE hChildStd_OUT_Rd = NULL;
    HANDLE hChildStd_OUT_Wr = NULL;

    if (!CreatePipe(&hChildStd_OUT_Rd, &hChildStd_OUT_Wr, &saAttr, 0)) {
        AppendConsole(u8"[致命错误] 无法创建底层通信管道！\n");
        isFlashing = false;
        return;
    }
    SetHandleInformation(hChildStd_OUT_Rd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW siStartInfo;
    PROCESS_INFORMATION piProcInfo;
    ZeroMemory(&piProcInfo, sizeof(PROCESS_INFORMATION));
    ZeroMemory(&siStartInfo, sizeof(STARTUPINFOW));
    siStartInfo.cb = sizeof(STARTUPINFOW);
    siStartInfo.hStdError = hChildStd_OUT_Wr;
    siStartInfo.hStdOutput = hChildStd_OUT_Wr;
    siStartInfo.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    siStartInfo.wShowWindow = SW_HIDE;

    std::string fullCmd = "cmd.exe /c " + cmd;

    int wsize_cmd = MultiByteToWideChar(CP_UTF8, 0, fullCmd.c_str(), -1, NULL, 0);
    std::vector<WCHAR> wcmd(wsize_cmd);
    MultiByteToWideChar(CP_UTF8, 0, fullCmd.c_str(), -1, wcmd.data(), wsize_cmd);

    BOOL bSuccess = CreateProcessW(NULL, wcmd.data(), NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &siStartInfo, &piProcInfo);

    if (!bSuccess) {
        AppendConsole(u8"[致命错误] 无法唤醒烧录程序！\n");
        AppendConsole(u8"[提示] 请确保烧录工具与本程序在同一文件夹！\n");
        CloseHandle(hChildStd_OUT_Rd);
        CloseHandle(hChildStd_OUT_Wr);
        isFlashing = false;
        return;
    }

    CloseHandle(hChildStd_OUT_Wr);

    DWORD dwRead;
    CHAR chBuf[256];
    while (ReadFile(hChildStd_OUT_Rd, chBuf, sizeof(chBuf) - 1, &dwRead, NULL) && dwRead != 0) {
        chBuf[dwRead] = '\0';

        int wsize = MultiByteToWideChar(CP_ACP, 0, chBuf, dwRead, NULL, 0);
        std::wstring wbuf(wsize, L'\0');
        MultiByteToWideChar(CP_ACP, 0, chBuf, dwRead, &wbuf[0], wsize);

        int u8size = WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), wsize, NULL, 0, NULL, NULL);
        std::string utf8buf(u8size, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), wsize, &utf8buf[0], u8size, NULL, NULL);

        AppendConsole(utf8buf);
    }

    WaitForSingleObject(piProcInfo.hProcess, INFINITE);
    DWORD exitCode;
    GetExitCodeProcess(piProcInfo.hProcess, &exitCode);

    CloseHandle(piProcInfo.hProcess);
    CloseHandle(piProcInfo.hThread);
    CloseHandle(hChildStd_OUT_Rd);

    AppendConsole(u8"\n====================================\n");
    if (exitCode == 0) {
        AppendConsole(u8"[成功] 固件写入完毕！芯片正在重启...\n");
    }
    else {
        AppendConsole(u8"[失败] 写入中断。请检查：\n1. 端口号是否正确？\n2. 芯片是否进入了 Boot 模式？\n");
    }

    isFlashing = false;
}

void HardwareModule::Draw(ID3D11Device* pd3dDevice) {
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), u8"硬件通信与烧录中心");
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::BeginTable("HardwareLayout", 2, ImGuiTableFlags_None)) {
        ImGui::TableSetupColumn("Settings", ImGuiTableColumnFlags_WidthFixed, 320.0f);
        ImGui::TableSetupColumn("Console", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);

        ImGui::TextColored(ImVec4(0.66f, 0.33f, 0.97f, 1.0f), u8"■ 目标芯片");
        ImGui::RadioButton(u8"ESP", &boardType, 0);
        ImGui::SameLine();
        ImGui::RadioButton(u8"32U4", &boardType, 1);

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.66f, 0.33f, 0.97f, 1.0f), u8"■ 端口配置");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputInt(u8" 通信端口", &comPortNum);
        ImGui::TextDisabled(u8"打开设备管理器看端口是com几");

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.66f, 0.33f, 0.97f, 1.0f), u8"■ 固件装载");

        ImGui::SetNextItemWidth(240.0f);
        ImGui::InputText(u8"##FirmwarePath", firmwarePath, 512);
        ImGui::SameLine();

        if (ImGui::Button(u8"浏览", ImVec2(-1.0f, 0))) {
            OPENFILENAMEW ofn;
            WCHAR szFile[260] = { 0 };
            ZeroMemory(&ofn, sizeof(OPENFILENAMEW));
            ofn.lStructSize = sizeof(OPENFILENAMEW);
            ofn.hwndOwner = NULL;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);

            if (boardType == 0) {
                ofn.lpstrFilter = L"ESP32 Binaries (*.bin)\0*.bin\0All Files (*.*)\0*.*\0";
            }
            else {
                ofn.lpstrFilter = L"AVR Hex Files (*.hex)\0*.hex\0All Files (*.*)\0*.*\0";
            }

            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

            if (GetOpenFileNameW(&ofn) == TRUE) {
                int u8size = WideCharToMultiByte(CP_UTF8, 0, ofn.lpstrFile, -1, NULL, 0, NULL, NULL);
                std::string utf8Path(u8size, '\0');
                WideCharToMultiByte(CP_UTF8, 0, ofn.lpstrFile, -1, &utf8Path[0], u8size, NULL, NULL);
                strcpy_s(firmwarePath, 512, utf8Path.c_str());
            }
        }

        if (boardType == 0) {
            ImGui::TextDisabled(u8"ESP系列请选择 .bin 格式文件");
        }
        else {
            ImGui::TextDisabled(u8"AVR系列请选择 .hex 格式文件");
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (isFlashing) {
            ImGui::BeginDisabled();
            ImGui::Button(u8"[ 正在注入固件... 勿断电 ]", ImVec2(-1.0f, 45));
            ImGui::EndDisabled();
        }
        else {
            if (ImGui::Button(u8"[ > ] 开始烧录物理重写", ImVec2(-1.0f, 45))) {
                std::thread(&HardwareModule::StartFlashing, this).detach();
            }
        }

        // =====================================
        // 右侧终端区 & 监视器控制 (全新排版)
        // =====================================
        ImGui::TableSetColumnIndex(1);
        ImGui::Indent(10.0f);

        ImGui::TextColored(ImVec4(0.0f, 0.8f, 1.0f, 1.0f), u8"■ 终端监视器");
        ImGui::Spacing();

        // 【第一排：波特率与开关控制】
        ImGui::SetNextItemWidth(90.0f);
        const char* baud_items[] = { "9600", "115200", "460800" };
        ImGui::Combo("##BaudRate", &baudRateIdx, baud_items, IM_ARRAYSIZE(baud_items));
        ImGui::SameLine();

        if (isMonitoring) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.9f, 0.3f, 0.3f, 1.0f));
            if (ImGui::Button(u8"[ 停止监视 ]")) {
                StopSerialMonitor();
            }
            ImGui::PopStyleColor(2);
        }
        else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.2f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.7f, 0.3f, 1.0f));
            if (ImGui::Button(u8"[ 开启监视 ]")) {
                if (isFlashing) {
                    AppendConsole(u8"\n[警告] 正在烧录中，无法开启监视器！\n");
                }
                else {
                    isMonitoring = true;
                    std::thread(&HardwareModule::StartSerialMonitor, this).detach();
                }
            }
            ImGui::PopStyleColor(2);
        }

        // 【第二排：终端操作工具栏，稳稳贴紧不断行】
        ImGui::Spacing();
        if (ImGui::Button(u8"复制全部")) {
            std::lock_guard<std::mutex> lock(consoleMutex);
            ImGui::SetClipboardText(consoleOutput.c_str());
        }
        ImGui::SameLine();
        if (ImGui::Button(u8"清空")) {
            std::lock_guard<std::mutex> lock(consoleMutex);
            consoleOutput.clear();
        }
        ImGui::SameLine();
        if (ImGui::Button(u8"导出并打开")) {
            ExportLog();
        }

        ImGui::Spacing();

        // 【第三排：终端日志输出框】
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.05f, 0.05f, 0.06f, 1.0f));
        ImGui::BeginChild("Console", ImVec2(0, -1), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);

        {
            std::lock_guard<std::mutex> lock(consoleMutex);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.2f, 1.0f, 0.2f, 1.0f));

            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(consoleOutput.c_str());
            ImGui::PopTextWrapPos();

            ImGui::PopStyleColor();
        }

        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
            ImGui::SetScrollHereY(1.0f);
        }

        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::Unindent(10.0f);

        ImGui::EndTable();
    }
}

void HardwareModule::Release() {
    StopSerialMonitor();
}
