#Requires -Version 7.0
param([switch]$Check)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$OutputEncoding = [Console]::OutputEncoding
Set-Location -LiteralPath $PSScriptRoot
$repo = 'hckwhr/hckwhr.github.io'
$base = 'beed19defdb8dd7f02920910bb29bb4ca98092b0'
$gitOptions = @('-c', "safe.directory=$($PSScriptRoot.Replace('\','/'))", '-c','credential.https://github.com.helper=', '-c','credential.https://github.com.helper=!gh auth git-credential')
function Invoke-SiteGit {
    & git @gitOptions @args
    if ($LASTEXITCODE -ne 0) { throw 'Git 操作未完成，请保留窗口。' }
}
if ((Invoke-SiteGit branch --show-current) -ne 'main' -or (Test-Path .git-auto-disable)) { throw '请核对 main 分支和仓库配置。' }
if ((Invoke-SiteGit remote get-url origin) -ne "https://github.com/$repo.git" -or (Invoke-SiteGit remote get-url --push origin) -ne "https://github.com/$repo.git") { throw '远程仓库不匹配。' }
if (Invoke-SiteGit diff --cached --name-only) { throw '暂存区已有更改，已保留。' }
$index = Get-Content -Raw -LiteralPath '.cache/publish-scope.json' | ConvertFrom-Json
$files = foreach ($entry in $index) {
    $file = $entry.path
    if ($file -notmatch '^(?:projects/mspm0[^/]+/|projects/SHA256SUMS$|assets/msp\d+\.svg$|study/|app\.js$|index\.html$|posts\.js$|publish\.ps1$|style\.css$)' -or
        $file -match '\.\.|:|H_demo|\.exe$|\.bat$|\.env|\.py$' -or (Get-FileHash -LiteralPath $file).Hash -ne $entry.sha) { throw "文件与审核版本不同 $file" }
    $file
}
foreach ($file in 'app.js','posts.js','study/study.js') {
    node --check $file
    if ($LASTEXITCODE -ne 0) { throw "$file 检查未通过" }
}
Write-Host "已核对 $($files.Count) 个文件。无需上传大文件。"
if ($Check) { return }
$account = gh api user --jq .login
if ($LASTEXITCODE -ne 0 -or $account -ne 'hckwhr') { throw '请使用 hckwhr 账户。' }
$sha = Invoke-SiteGit rev-parse HEAD
$remote = ((Invoke-SiteGit ls-remote origin refs/heads/main) -split '\s+')[0]
if ($remote -ne $base -and $remote -ne $sha) { throw '远端已有更新，已保留本地文件。' }
$title = 'feat(site): publish MSPM0 projects, course library and student profile'
if ($sha -eq $base) {
    Invoke-SiteGit add -- @files
    Invoke-SiteGit diff --cached --check -- . ':(exclude)projects/**'
    Invoke-SiteGit diff --cached --shortstat
    Invoke-SiteGit commit -m $title
    $sha = Invoke-SiteGit rev-parse HEAD
} elseif ((Invoke-SiteGit log -1 --format=%s) -ne $title -or (Invoke-SiteGit rev-parse HEAD~1) -ne $base) {
    throw '本地有其他提交，请先核对。'
}
if ($remote -ne $sha) { Invoke-SiteGit push origin main }
if (((Invoke-SiteGit ls-remote origin refs/heads/main) -split '\s+')[0] -ne $sha) { throw '远端提交未同步。' }
Write-Host "已同步 $sha，等待 GitHub Pages 更新。"
for ($i=0; $i -lt 30; $i++) {
    try {
        $page = Invoke-WebRequest -Uri "https://hckwhr.github.io/study/?v=$sha-$i" -SkipHttpErrorCheck -TimeoutSec 12
        if ($page.StatusCode -eq 200 -and $page.Content -match 'probability.zip') {
            Write-Host '学习资料已上线'
            Start-Process 'https://hckwhr.github.io/study/'
            return
        }
    } catch { Write-Host '正在等待网站响应…' }
    Start-Sleep -Seconds 5
}
Write-Warning '已上传，尚未确认 Pages 构建完成。'