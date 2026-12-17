# 博客使用说明（给自己看的）

网站：https://hckwhr.github.io/ ，仓库 `hckwhr/hckwhr.github.io`，发布分支 `main`。
推送到 `main` 后，GitHub Actions 会自动构建并部署，约几分钟后网站更新，不用手动传文件。

## 日常三件事（都在仓库根目录双击）

| 想干什么 | 双击 | 说明 |
|---|---|---|
| 写新文章 | `new-post.cmd` | 按提示输标题、slug，自动生成文章模板 |
| 本地预览 | `preview.cmd` | 自动打开 http://localhost:4321/ ，改文件保存后浏览器自动刷新；停止按 Ctrl+C |
| 发布上线 | `publish.cmd` | 拉取远程 → 列出变更让你确认 → 提交 → 推送，全程中文提示 |

发布前建议先 `preview.cmd` 看一眼没问题，再 `publish.cmd`。
`publish.cmd` 有护栏：不在 `main` 分支、单文件超过 20 MB、疑似密钥文件（`.env`、`.pem`、`.key` 等）都会拦下来停住，不会乱提交。

## 写文章

文章放在 `src/content/posts/`，一篇一个 `.md` 文件。**文件名就是网址**：`26h.md` → `/posts/26h/`，发布后不要改名。

文件开头是 frontmatter（文章信息），格式照 `26h.md`：

```yaml
---
title: "文章标题"          # 必填
published: 2026-12-17      # 必填，发布日期
description: "一句话简介"   # 显示在列表页
tags: [STM32, 步进电机]     # 标签，可多个
category: 电子设计竞赛      # 分类
pinned: false              # true = 置顶
author: 红尘客
slug: my-post              # 与文件名保持一致，不要改
---
```

正文就是普通 Markdown，`##` 是小标题，代码块、表格、公式都支持。

可选字段（需要时再加）：`updated: 日期`（更新日期）、`draft: true`（草稿，不发布）、`image: "封面图路径"`。

### 放图片

- 简单办法：图片放进 `public/` 下某个文件夹（如 `public/images/xxx.png`），正文里写 `![说明](/images/xxx.png)`。
- 图片尽量压缩到几百 KB 以内，单文件别超过 20 MB（发布脚本会拦）。

## 改站点配置（只动这几个文件）

都在 `src/config/` 下，改完预览确认再发布：

| 想改什么 | 文件 |
|---|---|
| 站名、网址、语言等基本信息 | `siteConfig.ts`（`site_url` 不要改，就是 https://hckwhr.github.io） |
| 头像、昵称、个人简介 | `profileConfig.ts` |
| 背景壁纸 | `backgroundWallpaper.ts`（见下） |
| 导航栏菜单 | `navBarConfig.ts` |
| 友链 | `friendsConfig.ts` |
| 相册 | `galleryConfig.ts` |

不要动 `astro.config.mjs` 里的 `site` / `base`，那是部署配置，改错网站链接会全坏。

## 壁纸库怎么用

背景壁纸在 `src/config/backgroundWallpaper.ts` 配置：

- `mode`：`overlay`（全屏背景+半透明内容，当前用的）、`banner`（顶部横幅）、`fullscreen`、`none`（无壁纸）。
- `src.desktop` / `src.mobile`：桌面/手机壁纸。写一个路径是固定一张；写成数组 `["图1", "图2"]` 是每次刷新随机一张。
- 自己的壁纸图：放到 `src/assets/images/` 下（如 `DesktopWallpaper/`、`MobileWallpaper/`），配置里写相对路径 `"assets/images/DesktopWallpaper/我的图.avif"`；或放 `public/` 下写 `"/路径"`。不要用 `d1`–`d6`、`m1`–`m6` 这些默认示例图的名字，以免以后被覆盖。
- 图片别太大，横图建议宽 1920 左右、压缩后再放进来。

## 常见报错

| 现象 | 怎么办 |
|---|---|
| `publish.cmd` 说不在 main 分支 | 终端里 `git checkout main` 后重试 |
| 推送失败 / fetch 失败 | 多半是网络或代理；检查梯子后重新双击 `publish.cmd`，已提交的内容不会丢 |
| 发布被拦截：文件过大 | 压缩图片/视频到 20 MB 以下再发布 |
| 发布被拦截：疑似密钥文件 | 把 `.env`、密钥类文件移出仓库，永远不要提交 |
| `preview.cmd` 打不开 / 端口被占 | 先关掉之前没关的预览窗口；或等一会重试 |
| 预览里文章不显示 | 检查 frontmatter：`title`、`published` 必填，日期格式 `2026-12-17`；`draft: true` 的是草稿不会显示 |
| 推送成功但网站没更新 | 去仓库 Actions 页看构建是否成功；构建失败时旧站保持不变，看日志里红色那一步的报错 |
| Actions 构建失败 | 常见是文章 frontmatter 写错或配置改坏；本地 `preview.cmd` 能复现就先在本地修好再发布 |

## 回滚（改坏了怎么办）

所有发布都有 git 历史，不会真丢。分两种：

1. **刚发布的这次改坏了**（最常用）：在终端执行
   ```
   git revert HEAD
   git push origin main
   ```
   这会生成一个"撤销"提交并重新部署，网站回到上一版。不要用 `git reset --hard` 强推。
2. **回到某个旧版本**：先 `git log --oneline` 看提交列表，找到想回到的提交号，再 `git revert <提交号>`（只撤销那一次）或找人帮忙处理。
   - 迁移前的旧站关键提交：`9610433`、`bab984f`（旧站最后的版本，留作保底，不要删）。

## 旧链接

旧站的 `#post/26h`、`#archives` 这类哈希链接会自动跳转到新站对应页面（`public/legacy-redirect.js`），分享出去的旧链接不用担心失效。
