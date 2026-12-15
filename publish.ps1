#Requires -Version 7.0
# 首次发布到 hckwhr 的个人 GitHub Pages。-Check 只检查本地文件。
param([switch]$Check)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$repo = 'hckwhr/hckwhr.github.io'
$url = "https://github.com/$repo.git"
$site = 'https://hckwhr.github.io/'
# 只信任本脚本所在的站点目录，不改变用户的全局 Git 设置。
$gitOptions = @('-c', "safe.directory=$($PSScriptRoot.Replace('\', '/'))")
$files = @(
    '.gitignore', '.nojekyll', 'index.html', 'style.css', 'app.js', 'posts.js', 'publish.ps1',
    'assets/avatar.svg', 'assets/star.svg', 'assets/agent.svg', 'assets/chip.webp',
    'assets/instrument.webp', 'assets/spectrum.webp', 'assets/twilight.webp',
    'assets/summer.webp', 'assets/moon.webp'
)

function Invoke-CheckedCommand {
    param([string]$Program, [string[]]$Arguments)
    if ($Program -eq 'git') {
        & git @gitOptions @Arguments
    } else {
        & $Program @Arguments
    }
    if ($LASTEXITCODE -ne 0) { throw "$Program $($Arguments[0]) 执行失败，已停止。" }
}

function Get-GitHubInfo([string]$Path) {
    $result = gh api $Path 2>&1
    if ($LASTEXITCODE -eq 0) { return ($result | ConvertFrom-Json) }
    if ("$result" -notmatch 'HTTP 404') { throw "$result" }
}

foreach ($file in $files) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "缺少文件 $file" }
}
Invoke-CheckedCommand node @('--check', 'app.js')
Invoke-CheckedCommand node @('--check', 'posts.js')
if (-not (Test-Path -LiteralPath .git) -or (Test-Path -LiteralPath .git-auto-disable)) {
    throw '请在已初始化且允许提交的站点仓库中运行。'
}
if ((Invoke-CheckedCommand git @('branch','--show-current')) -ne 'main') { throw '当前分支应为 main。' }
if (Invoke-CheckedCommand git @('diff','--cached','--name-only')) { throw '暂存区已有改动，已保留。' }
$remotes = Invoke-CheckedCommand git @('remote')
if ($remotes -contains 'origin') {
    $pushUrls = @(Invoke-CheckedCommand git @('remote','get-url','--all','--push','origin'))
    if ($pushUrls.Count -ne 1 -or $pushUrls[0] -ne $url -or (git @gitOptions remote get-url origin) -ne $url) {
        throw 'origin 与个人主页仓库不一致。'
    }
}
if ($Check) {
    Write-Host "已检查 $($files.Count) 个站点文件、JavaScript 语法、main 分支、暂存区和远程配置。"
    return
}
Write-Host '正在核对 GitHub 账号和主页仓库…'
if ((Invoke-CheckedCommand gh @('api','user','--jq','.login')) -ne 'hckwhr') {
    throw '请在本机 GitHub CLI 中切换到 hckwhr。'
}
$remote = Get-GitHubInfo "repos/$repo"
if ($remote -and ($remote.private -or $remote.full_name -ne $repo)) { throw '仓库名称或可见性不符。' }

git @gitOptions rev-parse --verify --quiet HEAD | Out-Null
if ($LASTEXITCODE -ne 0) {
    if ($remote -and $remote.size -gt 0) { throw '远端已有内容，已停止首次发布。' }
    Invoke-CheckedCommand git (@('add','--') + $files)
    Invoke-CheckedCommand git @('diff','--cached','--check')
    Invoke-CheckedCommand git @('diff','--cached','--stat')
    Invoke-CheckedCommand git @('commit','-m','feat(site): showcase Gowin FPGA projects and link the signal processing lab')
} elseif (Invoke-CheckedCommand git @('status','--porcelain')) {
    throw '已有本地提交和未提交的文件，请先核对改动。'
}
$sha = Invoke-CheckedCommand git @('rev-parse','HEAD')
if (-not $remote) { Invoke-CheckedCommand gh @('repo','create',$repo,'--public') }
if ($remotes -notcontains 'origin') { Invoke-CheckedCommand git @('remote','add','origin',$url) }
# 让本次 GitHub 操作使用已登录的 gh 账户。
$gitOptions += @('-c','credential.https://github.com.helper=','-c','credential.https://github.com.helper=!gh auth git-credential')
Invoke-CheckedCommand git @('push','-u','origin','main')
$branch = Invoke-CheckedCommand git @('ls-remote','origin','refs/heads/main')
if (($branch -split '\s+')[0] -ne $sha) { throw '远程 main 与本地提交不一致。' }
Write-Host "GitHub main 已核对 $sha"
$pages = Get-GitHubInfo "repos/$repo/pages"
if (-not $pages) {
    Invoke-CheckedCommand gh @('api','--method','POST',"repos/$repo/pages",'-f','source[branch]=main','-f','source[path]=/','--silent')
} elseif ($pages.source.branch -ne 'main' -or $pages.source.path -ne '/') {
    throw '仓库已有其他 Pages 来源，已保留原设置。'
}
Write-Host '正在等待 GitHub Pages 发布，验证通过后会自动打开主页…'
for ($i = 0; $i -lt 30; $i++) {
    $page = Invoke-WebRequest -Uri $site -SkipHttpErrorCheck -TimeoutSec 15
    if ($page.StatusCode -eq 200 -and $page.Content -match 'hckwhr.github.io/audio-spectrum-lab/') {
        Write-Host "主页已上线 $site"
        Start-Process $site
        return
    }
    Start-Sleep -Seconds 5
}
Write-Warning "已推送，尚未确认主页上线。请查看 https://github.com/$repo/actions"
