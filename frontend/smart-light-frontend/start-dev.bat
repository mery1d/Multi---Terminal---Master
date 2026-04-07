@echo off
echo 正在启动LightLinkStation开发服务器...
echo.
echo 请确保已安装HBuilderX和uni-app CLI
echo.

:: 检查node_modules是否存在
if not exist "node_modules" (
    echo 正在安装依赖...
    npm install --registry=https://registry.npmmirror.com
)

:: 启动开发服务器
echo 正在启动H5开发服务器...
echo 启动完成后访问: http://localhost:3000
npm run dev:h5

pause