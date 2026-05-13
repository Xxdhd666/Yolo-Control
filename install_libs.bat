@echo off
chcp 65001 >nul
setlocal
set "PY_PATH=python_core"

echo [1/4] 正在开启插件加载权限 (修改 ._pth 文件)...
:: 这一步非常关键，否则 Python 认不出安装的库
powershell -Command "(GC '%PY_PATH%\python311._pth') -replace '#import site', 'import site' | Out-File -encoding ASCII '%PY_PATH%\python311._pth'"

echo [2/4] 正在获取插件管家 get-pip.py...
curl -L -o get-pip.py https://bootstrap.pypa.io/get-pip.py

echo [3/4] 正在安装 pip...
"%PY_PATH%\python.exe" get-pip.py --no-warn-script-location

echo [4/4] 正在安装炼丹核心库 (torch, pandas, onnx)...
echo (这步比较慢，请保持网络畅通...)
"%PY_PATH%\python.exe" -m pip install torch pandas onnx --no-warn-script-location

echo.
echo ==================================================
echo ✅ 环境配置完成！你的绿色炼丹炉已具备完整战力。
echo ==================================================
del get-pip.py
pause