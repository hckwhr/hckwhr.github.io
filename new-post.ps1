# 新建一篇文章：在 src/content/posts/ 下生成带 frontmatter 的 Markdown 模板
# 双击 new-post.cmd 即可，按提示输入标题和 slug（网址里用的英文名）。
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot

Write-Host "==== 新建文章 ====" -ForegroundColor Cyan

$title = Read-Host "文章标题（中文也可以）"
if (-not $title.Trim()) {
    Write-Host "标题不能为空，已取消。" -ForegroundColor Yellow
    Read-Host "按回车键关闭窗口"
    exit 0
}

$slug = Read-Host "slug（网址用的英文小写名，如 my-first-post；直接回车则用日期）"
$slug = $slug.Trim().ToLower()
if (-not $slug) { $slug = "post-" + (Get-Date -Format "yyyyMMdd-HHmm") }
if ($slug -notmatch '^[a-z0-9]+(-[a-z0-9]+)*$') {
    Write-Host "[已停止] slug 只能包含小写字母、数字和连字符，且不能以连字符开头/结尾：$slug" -ForegroundColor Red
    Read-Host "按回车键关闭窗口"
    exit 1
}

$category = Read-Host "分类（可留空，如：电子设计竞赛）"
$tagsInput = Read-Host "标签（可留空，多个用逗号分隔，如：STM32, 步进电机）"
$description = Read-Host "一句话简介（可留空，显示在文章列表里）"

$postsDir = Join-Path $PSScriptRoot "src\content\posts"
if (-not (Test-Path -LiteralPath $postsDir)) { New-Item -ItemType Directory -Path $postsDir | Out-Null }
$filePath = Join-Path $postsDir "$slug.md"
if (Test-Path -LiteralPath $filePath) {
    Write-Host "[已停止] 文件已存在，不会覆盖：src\content\posts\$slug.md" -ForegroundColor Red
    Read-Host "按回车键关闭窗口"
    exit 1
}

$tags = @()
if ($tagsInput.Trim()) {
    $tags = $tagsInput -split '[,，]' | ForEach-Object { $_.Trim() } | Where-Object { $_ }
}
$tagsYaml = "[" + ($tags -join ", ") + "]"
$today = Get-Date -Format "yyyy-MM-dd"
# 标题/简介里的双引号转义，避免 frontmatter 语法出错
$titleYaml = $title.Trim().Replace('"', '\"')
$descYaml = $description.Trim().Replace('"', '\"')

$content = @"
---
title: "$titleYaml"
published: $today
description: "$descYaml"
tags: $tagsYaml
category: $category
pinned: false
author: 红尘客
slug: $slug
---

在这里写正文，支持 Markdown。

## 小标题

正文段落。图片可以放在文章同目录或 public 目录，写法见《README-使用说明.md》。
"@

# UTF-8 无 BOM 写入，避免构建工具读到奇怪字符
[System.IO.File]::WriteAllText($filePath, $content, (New-Object System.Text.UTF8Encoding($false)))

Write-Host ""
Write-Host "已创建：src\content\posts\$slug.md" -ForegroundColor Green
Write-Host "发布后网址：https://hckwhr.github.io/posts/$slug/"
Write-Host "提醒：文件名就是网址的一部分，之后不要随便改名或改 slug，否则旧链接会失效。"
$open = Read-Host "现在用记事本打开编辑吗？输入 y 回车打开，其他键跳过"
if ($open -eq "y" -or $open -eq "Y") { Start-Process notepad.exe -ArgumentList $filePath }
Read-Host "按回车键关闭窗口"
