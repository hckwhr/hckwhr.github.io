# 本地预览博客：启动开发服务器并自动打开浏览器
# 双击 preview.cmd 即可；关闭时在这个窗口按 Ctrl+C。
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot

Write-Host "==== 本地预览博客 ====" -ForegroundColor Cyan

if (-not (Get-Command pnpm -ErrorAction SilentlyContinue)) {
    Write-Host "[已停止] 没找到 pnpm。请先装 Node.js 24，再运行：corepack enable" -ForegroundColor Red
    Read-Host "按回车键关闭窗口"
    exit 1
}

if (-not (Test-Path -LiteralPath "node_modules")) {
    Write-Host "第一次运行，正在安装依赖（只需要这一次，可能要几分钟）..."
    pnpm install --frozen-lockfile
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[已停止] 依赖安装失败，请看上面的报错（常见原因：网络/代理）。" -ForegroundColor Red
        Read-Host "按回车键关闭窗口"
        exit 1
    }
}

Write-Host "正在启动预览，浏览器会自动打开 http://localhost:4321/"
Write-Host "改完文章保存后，浏览器会自动刷新。停止预览：在本窗口按 Ctrl+C。"
Write-Host ""
# --open 自动开浏览器；开发模式改文件即时生效，不用重新构建
pnpm dev --open
