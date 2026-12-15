#Requires -Version 7.0
# 将站点和审核过的电赛源码发布到 GitHub Pages。-Check 只检查本地文件。
param([switch]$Check)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$repo = 'hckwhr/hckwhr.github.io'
$url = "https://github.com/$repo.git"
$site = 'https://hckwhr.github.io/'
# 只信任本脚本所在的站点目录，不改变用户的全局 Git 设置。
$gitOptions = @('-c', "safe.directory=$($PSScriptRoot.Replace('\', '/'))")
$files = @(
    '.gitattributes', 'index.html', 'style.css', 'app.js', 'posts.js', 'liquid.js', 'publish.ps1',
    'assets/avatar.webp', 'assets/bar.svg', 'assets/car.svg', 'assets/aurora.webp',
    'vendor/liquid-dom/index.js', 'vendor/liquid-dom/chunk-VZK7DLTH.js',
    'vendor/liquid-dom/LICENSE', 'projects/SHA256SUMS'
)
$sources = foreach ($line in Get-Content -LiteralPath 'projects/SHA256SUMS') {
    if ($line -cnotmatch '^([a-f0-9]{64})  (projects/(24h|26h)/[a-zA-Z0-9_./ -]+\.(?:c|h|inc|s|txt|md|uvprojx|ioc))$') {
        throw '源码清单含有未审核的路径。'
    }
    $path = $Matches[2]
    $digest = $Matches[1]
    if ($path -match '\.\.|H_demo|/models/' -or (Get-FileHash -LiteralPath $path).Hash -ne $digest) {
        throw "文件与发布清单不符 $path"
    }
    $path
}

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
Invoke-CheckedCommand node @('--check', 'liquid.js')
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
    Write-Host "已检查 $($files.Count) 个站点文件、$($sources.Count) 个源码文件、JavaScript 语法、main 分支、暂存区和远程配置。"
    return
}
Write-Host '正在核对 GitHub 账号和主页仓库…'
if ((Invoke-CheckedCommand gh @('api','user','--jq','.login')) -ne 'hckwhr') {
    throw '请在本机 GitHub CLI 中切换到 hckwhr。'
}
$remote = Get-GitHubInfo "repos/$repo"
if (-not $remote -or $remote.private -or $remote.full_name -ne $repo -or $remotes -notcontains 'origin') {
    throw '请核对个人主页仓库和 origin。'
}
$remoteHead = Invoke-CheckedCommand gh @('api',"repos/$repo/commits/main",'--jq','.sha')
Invoke-CheckedCommand git @('merge-base','--is-ancestor',$remoteHead,'HEAD')
Invoke-CheckedCommand git (@('add','--') + $files + $sources)
if (Invoke-CheckedCommand git @('diff','--cached','--name-only')) {
    # 厂商库和嵌入式源码保留原有空格及换行，已逐文件核对 SHA-256。
    Invoke-CheckedCommand git @('diff','--cached','--check','--','.',':(exclude)projects/**',':(exclude)vendor/**')
    Invoke-CheckedCommand git @('diff','--cached','--shortstat')
    Invoke-CheckedCommand git @('commit','-m','feat(site): publish 26H and 24H firmware in a Liquid DOM blog')
}
$sha = Invoke-CheckedCommand git @('rev-parse','HEAD')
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
    $page = Invoke-WebRequest -Uri "${site}?v=$sha" -SkipHttpErrorCheck -TimeoutSec 15
    if ($page.StatusCode -eq 200 -and $page.Content -match 'assets/avatar.webp' -and $page.Content -match 'liquid.js') {
        Write-Host "主页已上线 $site"
        Start-Process $site
        return
    }
    Start-Sleep -Seconds 5
}
Write-Warning "已推送，尚未确认主页上线。请查看 https://github.com/$repo/actions"
