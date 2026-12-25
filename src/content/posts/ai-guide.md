---
title: "如何科学上网以及使用国外AI"
slug: ai-guide
published: 2026-12-25
description: "写给新生的入门文档：Clash 安装与节点导入、ChatGPT 与 Codex 客户端和 CLI、中转站与 cc-switch 配置、Claude Code、Muse、国内 AI 以及 GitHub 注册。"
image: "/assets/posts/ai-guide/img-000.png"
tags: ["AI", "Clash", "Codex", "Claude Code", "新手教程"]
category: "开发工具"
author: 红尘客
---

## 如何使用梯子

### clash

https://clash.download/ 

这是clash的下载链接 根据你电脑类型选下载哪个版本 

![配图1](/assets/posts/ai-guide/img-000.png)

不要下载clash for windows

因为已经不维护了

如果是mac

![配图2](/assets/posts/ai-guide/img-001.png)

如果是Linux 即使用ubuntu虚拟机 等等情况下

![配图3](/assets/posts/ai-guide/img-002.png)

这只是一个梯子软件 

安装完后页面是

![配图4](/assets/posts/ai-guide/img-003.png)

然后建议打开![配图5](/assets/posts/ai-guide/img-004.png)

系统代理和规则模式 

以及最重要的

![配图6](/assets/posts/ai-guide/img-005.png)

这是TUN模式 必须打开

规则模式即国外IP才使用梯子 国内IP网站仍然使用国内IP

特殊情况下开全局

![配图7](/assets/posts/ai-guide/img-006.png)

全局模式就是不管是国内国外网站阅览都使用梯子国外IP

### 魔戒

[魔戒.net](https://www.mojie.me/#/login)

自己注册重置购买梯子

### 猫猫云

[猫猫云官网 | 稳定如猫的高性价比网络服务 | 猫猫云网络服务](https://app.maomao234.com/?code=MSlZah2v#/register)

### 自由猫

[欢迎回来 · Freecat 🐾自由猫](https://us.freecat.cloud/#/login)



## 上面只是clash教程 下面是如何导入梯子

我只做以下推荐的梯子

### 云边AI

[AI云边](https://www.claudeborder.info/#/dashboard)

上面是链接 这个的优点是纯度还行 而且支持多个国家的 

![配图8](/assets/posts/ai-guide/img-007.png)

如图所示

这个一个月44块钱

你如果不想充钱也可以先用我的 我冲了3个月的 但是后续不会续充了 

https://kKY33m.claudeborder.de:8443/api/v1/client/86be99e3ef3c41e874123c974d35fd45

这是订阅链接 

把这个链接输入到

![配图9](/assets/posts/ai-guide/img-008.png)

然后点击导入就好

### 自建

自建是有一定难度的

我觉得你们应该挺有困难的 我已经自建完成了

一会把文件发出来

这个只支持导入文件到电脑

如果在手机也要导入文件 覆盖手机自带的YAML文件才行

![配图10](/assets/posts/ai-guide/img-009.png)

这两个文件 我都做好了分流可以正常使用 但是我后续应该只会继续重置第一个文件

所以这个月第三个还是能正常用的

下个月就不能用了

## 如何下载chatgpt和codex

### 客户端安装

直接在微软商店里面搜索安装就行

![配图11](/assets/posts/ai-guide/img-010.png)

去里面搜索chatgpt就行

![配图12](/assets/posts/ai-guide/img-011.png)

### 如何安装cli

CLI是什么意思 即使用命令行中进行操作

![配图13](/assets/posts/ai-guide/img-012.png)

例如这种 在黑色运行框中运行

### 前置条件以及在电脑安装教程

打开「Windows PowerShell」。先从 [Git for Windows](https://git-scm.com/install/windows) 安装 Git，安装后重新打开终端。

怎么打开终端

先按键盘win+r

![配图14](/assets/posts/ai-guide/img-013.png)

然后输入powershell



```
git --version
```

检测git版本 能显示版本号即可

从 [Node.js 官网](https://nodejs.org/zh-cn/download) 安装当前 LTS 版本。重新打开终端并检查：



```
node -v
npm -v
```

然后安装 Codex CLI：



```
npm install -g @openai/codex
codex --version
```

**完成标志**：版本检查能显示版本号，没有「找不到命令」的提示。

### 如何使用稳定中转站

由于你在国内且没有稳定交付国外订阅的渠道

想在自己电脑稳定使用codex和gpt 我还是推荐使用中转站

这里我只推荐两个中转站

一个是micuapi

[米醋API](https://www.micuapi.ai/)

一个是有🐟api

[有鱼API](https://apiyouyu.com/keys?pageSize=50)

这两个站长我都认识 

如图

![配图15](/assets/posts/ai-guide/img-014.png)

![配图16](/assets/posts/ai-guide/img-015.png)

两个站长我都认识 而且我没有打广告

充值建议用我的推广链接（互利共赢一下 我有点抽成）

https://apiyouyu.com/sign-up?aff=sD7f 

这是有🐟的

https://www.micuapi.ai/sign-up?aff=iibx

这是米醋的

## 如何使用中转 以及ccswitch

在你已经按我教程的情况下可以使用梯子后一定能打开Github

那就打开以下这个链接

[farion1231/cc-switch：一款跨平台桌面一体化助手，支持 Claude Code、Codex、OpenCode、DeepSeek Harness 等。唯一官方网站：ccswitch.io](https://github.com/farion1231/cc-switch)

这个GitHub链接

[CC Switch 官方网站 - AI 编程工具统一管理平台](https://ccswitch.io/zh/)

这个是官方下载链接

使用这个链接下载ccswitch

然后返回中转站的网站 我这里以有🐟为例

![配图17](/assets/posts/ai-guide/img-016.png)

点击创建API密钥

![配图18](/assets/posts/ai-guide/img-017.png)

选择openai

![配图19](/assets/posts/ai-guide/img-018.png)

建议选这两个配置

然后点击

![配图20](/assets/posts/ai-guide/img-019.png)

创建

然后![配图21](/assets/posts/ai-guide/img-020.png)

选择ccswitch

![配图22](/assets/posts/ai-guide/img-021.png)

这样配置

然后打开ccswitch

![配图23](/assets/posts/ai-guide/img-022.png)![配图24](/assets/posts/ai-guide/img-023.png)

点击导入就好了

![配图25](/assets/posts/ai-guide/img-024.png)

在这里就能看到你刚才导入的

然后你就能使用cli的codex了

具体用法是

win+r

打开Powershell

然后输入codex

![配图26](/assets/posts/ai-guide/img-025.png)

按下回车

![配图27](/assets/posts/ai-guide/img-026.png)

至此你成功使用上了gpt的cli端

如果你在这个状态下打开chatgpt的客户端

![配图28](/assets/posts/ai-guide/img-027.png)

这里也会显示是中转名称

## 如何安装并使用claude code

环境配置是一致的

​	powershell 执行安装命令：



```
irm https://claude.ai/install.ps1 | iex
```

关闭并重新打开终端，再检查版本：



```
claude --version
```

**完成标志**：版本检查能显示版本号，没有「找不到命令」的提示。

同样的在中转中选中claudecode然后设置apikey 然后导入ccswitch里面正常使用就行

claude code就是代码写的好 但是很贵 非常贵

### 全部教程

[简易模式 · 从这里开始 | micuapi](https://docs.micuapi.ai/)

这个是micuapi的教程网址

## muse注册以及使用

.https://ip-info.com/web-proxy

打开这个网站

不要下载里面软件

把节点换成日本或者美国

然后输入muse.ai

全程打开梯子 不然会很卡

然后注册用自己QQ邮箱就行

## 国内AI使用

### deep seek

[DeepSeek | 下载 DeepSeek](https://www.deepseek.com/download/)

在这个网站中下载并安装

然后在自己的客户中充钱 直接登录就行

只以deepseek为例 其他的国模AI都不太行

## 如何注册使用github

**注册步骤**

1. 打开 [https://github.com](https://l.meta.ai/?u=https%3A%2F%2Fgithub.com&h=AUA6arqMvOsolYeTI3vvbBE8BFT5nTi9NlZHFcqwYyaadYZkhNOvZaZ9nbzm4Y372hIPz-oKoYoYCE1Al5cDt3_LCWuenVQcJET14K8oDd2eT6L9WC8JuQFoIgh3ez7XylpGLw) ，点右上角 **Sign up**。

2. 填邮箱，点 Continue。

3. 设置密码，至少 15 位，或者 8 位以上且同时包含数字和字母。别用和其他网站相同的密码。

4. 设置用户名。用户名会出现在你的主页地址里，比如 github.com/你的用户名，之后改名很麻烦，慎重选：用英文和数字，别带中文和空格，别用一串乱码，以后写简历、交作业都要用它。

5. 选是否接收产品邮件，填 y 或 n 都行，不影响使用。

6. 做人机验证，按提示完成拼图或点选。

7. 点 Create account，GitHub 会往你邮箱发一个 6 位验证码，填进去完成验证。收不到就检查垃圾邮件箱。

8. **GitHub 注册**只能在网页上做，就是刚才文档里那套，没有终端注册的说法。

   **终端里填名字和邮箱**是这条命令：

   bash

   ```
   git config --global user.name "你的名字"
   git config --global user.email "你的邮箱"
   ```

   它不联网、不验证、不创建账号，只是在你电脑上记下“以后提交代码时署名写谁”。填的邮箱最好和 GitHub 账号邮箱一致，这样提交记录才会算到你的 GitHub 主页上；填错了代码照样能提交，只是主页上不显示你的头像。

   **终端里登录 GitHub**是另一回事，用官方工具 GitHub CLI：

   bash

   ```
   gh auth login
   ```

   它会让你在浏览器里授权，授权完终端就能推送代码、建仓库。这也不是注册，前提是你已经有 GitHub 账号。

