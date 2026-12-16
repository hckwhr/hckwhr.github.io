# 一键发布博客：拉取 -> 检查 -> 确认变更 -> 提交 -> 推送
# 双击 publish.cmd 即可，不要直接改这个文件里的逻辑，除非你知道在做什么。
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot

function Stop-WithMessage($msg) {
    Write-Host ""
    Write-Host "[已停止] $msg" -ForegroundColor Red
    Write-Host "没有继续执行后面的步骤，仓库不会被乱改。处理好上面的问题后，再双击 publish.cmd 即可。"
    Read-Host "按回车键关闭窗口"
    exit 1
}

Write-Host "==== 一键发布博客 ====" -ForegroundColor Cyan

# 1. 基础检查：git 是否可用、是不是 git 仓库、分支是不是 main
if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    Stop-WithMessage "没找到 git，请先安装 Git for Windows。"
}
git rev-parse --is-inside-work-tree *> $null
if ($LASTEXITCODE -ne 0) { Stop-WithMessage "当前文件夹不是 git 仓库，请确认 publish.cmd 放在博客仓库根目录。" }

$branch = (git branch --show-current).Trim()
if ($branch -ne "main") {
    Stop-WithMessage "当前分支是 '$branch'，不是 main。发布只允许在 main 分支上进行，请先切回 main（git checkout main）。"
}
$remote = git remote get-url origin 2>$null
if ($LASTEXITCODE -ne 0 -or -not $remote) { Stop-WithMessage "没有找到远程仓库 origin，无法推送。" }
Write-Host "远程仓库：$remote"

# 2. 拉取远程最新（rebase）。工作区有未提交改动时不硬拉，避免冲突把文件弄乱。
$dirtyBefore = git status --porcelain
Write-Host "正在检查远程更新..."
git fetch origin main
if ($LASTEXITCODE -ne 0) { Stop-WithMessage "git fetch 失败，可能是网络或代理问题。检查网络后重试。" }

$behind = [int](git rev-list --count HEAD..origin/main)
if ($behind -gt 0) {
    if ($dirtyBefore) {
        Stop-WithMessage "远程有 $behind 个新提交，而你本地还有未提交的改动。为避免冲突已停止：请先把本地改动提交或暂存，再重新运行。"
    }
    Write-Host "远程有 $behind 个新提交，正在拉取（rebase）..."
    git pull --rebase origin main
    if ($LASTEXITCODE -ne 0) { Stop-WithMessage "拉取失败（可能有冲突）。请打开终端手动处理冲突，或找人帮忙，不要强行推送。" }
    Write-Host "拉取完成。"
} else {
    Write-Host "远程没有新提交。"
}

# 3. 检查变更：清单、单文件大小、疑似密钥文件
$statusLines = git status --porcelain
if (-not $statusLines) {
    # 没有新改动，但可能有已提交未推送的提交
    $ahead = [int](git rev-list --count origin/main..HEAD)
    if ($ahead -gt 0) {
        Write-Host "没有新的文件改动，但有 $ahead 个已提交未推送的提交，正在推送..."
        git push origin main
        if ($LASTEXITCODE -ne 0) { Stop-WithMessage "推送失败，请看上面的报错（常见原因：网络、登录过期）。" }
        Write-Host "推送成功！等 GitHub Actions 构建完（约几分钟）网站就会更新。" -ForegroundColor Green
    } else {
        Write-Host "没有任何改动，不需要发布。" -ForegroundColor Yellow
    }
    Read-Host "按回车键关闭窗口"
    exit 0
}

Write-Host ""
Write-Host "本次将要发布的变更：" -ForegroundColor Cyan
git status --short

$secretPattern = '(?i)(^|/)(\.env(\..*)?|id_rsa.*|id_ed25519.*|.*secret.*|.*credential.*|.*\.pem|.*\.key|.*\.pfx|.*\.p12)$'
$blocked = @()
foreach ($line in $statusLines) {
    # porcelain 格式：XY + 空格 + 路径（重命名为 old -> new）
    $path = $line.Substring(3).Trim().Trim('"')
    if ($path -match ' -> ') { $path = ($path -split ' -> ')[-1].Trim().Trim('"') }
    if ($path -match $secretPattern) {
        $blocked += "疑似密钥/私密文件：$path"
        continue
    }
    if ($path -match '^(node_modules|dist)/') {
        $blocked += "不该提交的目录：$path（应在 .gitignore 里）"
        continue
    }
    if (Test-Path -LiteralPath $path -PathType Leaf) {
        $sizeMB = (Get-Item -LiteralPath $path).Length / 1MB
        if ($sizeMB -gt 20) {
            $blocked += ("文件过大：{0}（{1:N1} MB，超过 20 MB 上限，请先压缩或改放图床）" -f $path, $sizeMB)
        }
    }
}
if ($blocked.Count -gt 0) {
    Write-Host ""
    Write-Host "以下文件被拦截，发布已停止：" -ForegroundColor Red
    $blocked | ForEach-Object { Write-Host "  - $_" -ForegroundColor Red }
    Stop-WithMessage "请移走或处理这些文件后，再重新运行 publish.cmd。"
}

# 4. 让用户确认
Write-Host ""
$confirm = Read-Host "确认发布以上变更吗？输入 y 回车继续，其他任意键取消"
if ($confirm -ne "y" -and $confirm -ne "Y") {
    Write-Host "已取消，没有提交任何东西。"
    Read-Host "按回车键关闭窗口"
    exit 0
}

# 5. 提交（默认信息带日期，可自己输入）
$defaultMsg = "更新博客 " + (Get-Date -Format "yyyy-MM-dd HH:mm")
$msg = Read-Host "提交说明（直接回车用默认：$defaultMsg）"
if (-not $msg.Trim()) { $msg = $defaultMsg }

git add -A
if ($LASTEXITCODE -ne 0) { Stop-WithMessage "git add 失败。" }
git commit -m $msg
if ($LASTEXITCODE -ne 0) { Stop-WithMessage "git commit 失败，请看上面的报错。" }

# 6. 推送
Write-Host "正在推送到 GitHub..."
git push origin main
if ($LASTEXITCODE -ne 0) {
    Stop-WithMessage "推送失败（提交已保存在本地，不会丢）。常见原因：网络/代理、GitHub 登录过期。修好后重新双击 publish.cmd，它会把未推送的提交推上去。"
}

Write-Host ""
Write-Host "发布成功！" -ForegroundColor Green
Write-Host "GitHub Actions 会自动构建部署，约几分钟后打开 https://hckwhr.github.io/ 就能看到更新。"
Write-Host "构建进度：仓库页面 -> Actions 标签页。"
Read-Host "按回车键关闭窗口"
