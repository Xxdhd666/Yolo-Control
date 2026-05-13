@echo off
chcp 65001 >nul
:: 要打包的文件列表
set "files=AppUI.h AppUI.cpp main.cpp UIModule.h YoloModule.cpp YoloEngine.hpp YoloModule.h HardwareModule.h HardwareModule.cpp SandboxModule.cpp SandboxModule.h MouseRecorder.h MouseRecorder.cpp TrajetoryPredictor.cpp TrajetoryPredictor.h"
set "outfile=代码汇总.txt"

:: 清空旧文件
echo. > "%outfile%"

for %%f in (%files%) do (
    echo ========== %%f ========== >> "%outfile%"
    if exist "%%f" (
        type "%%f" >> "%outfile%"
    ) else (
        echo 【文件不存在】 >> "%outfile%"
    )
    echo. >> "%outfile%"
    echo. >> "%outfile%"
)

echo 生成完成！已保存为 %outfile%
pause