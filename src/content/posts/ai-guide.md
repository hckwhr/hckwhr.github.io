---
title: "如何科学上网以及使用国外AI"
slug: ai-guide
published: 2026-12-25
description: "写给新生的入门文档：Clash 安装与节点导入、ChatGPT 与 Codex 客户端和 CLI、中转站与 cc-switch 配置、Claude Code、Agent 使用指南、Muse、国内 AI 以及 GitHub 注册。"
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

## Agent 使用指南（概念与选型）

> 这一节参考了朋友梅雪的《Agent使用指南》并重新整理，原文更详细，值得一读：[Agent使用指南 - 梅雪的博客](https://yzsnow.github.io/posts/agent%E4%BD%BF%E7%94%A8%E6%8C%87%E5%8D%97/)。感谢分享。

前面讲的是怎么把工具装上、把网络打通。这一节讲装好之后怎么理解、怎么选、怎么不出事。先说三句最重要的话：

1. 现在的 AI 不只是聊天，它能读你电脑里的文件、改代码、自己跑命令验证，这类东西叫 Agent。
2. 想让 Agent 干活，一般要给它一把钥匙，也就是 API Key，证明是你在用、从你的账户扣费。
3. 国外模型基本要走代理；只用国产模型的话，不折腾网络也能跑起来。

### 先把几个词搞懂

**大模型（LLM）**就是 ChatGPT、Claude、Gemini、DeepSeek 背后那个大脑，本质是根据你给的文字预测接下来最该出现的文字。记住三点：它默认不联网，只知道训练时见过的内容；它会一本正经地胡说，给你的电阻值、寄存器地址、库函数名都必须自己核对；它的记忆有限，这个上限叫上下文窗口，用 Token 计量。

**Token**是模型处理文字的最小单位。粗略估算，一个汉字约 1 到 1.5 个 Token，一个英文单词约 1.3 个，一段 100 行代码约 800 到 1500 个。输入和输出都要计费，所以长文档、大项目会变贵，聊太久也要用压缩上下文的命令清理。

**API、API Key、Base URL**用寄快递打比方：API 是收件窗口，你按格式发请求、它回结果；API Key 是你的会员卡号，一般是 `sk-` 开头的一串密钥；Base URL 是快递公司的地址，决定请求发到哪台服务器。关键点是同一个工具可以接不同的服务商：工具装在你电脑上是你的，模型是租的，改地址和钥匙就能换一家。这就是前面说的接中转站。

**Agent 和普通聊天 AI 的区别**：聊天 AI 是你问一句它答一句；Agent 是你给一个目标，它自己拆步骤、调工具、检查结果。比如你让它合并一堆 CSV 并画折线图，它会先看有哪些文件、读表头、写脚本、运行、发现报错再改、最后汇报。它会读写你的文件、运行命令，这是它强大的原因，也是你必须小心的原因。

**三种形态**：CLI 是在黑框框里敲字，最灵活、能进服务器，但新手看着怕；桌面 App 是普通窗口程序，能点能看文件；Web 是浏览器打开，不用装。Claude Code 是 CLI，Codex 有桌面版也有命令行版。

### 工具怎么选

| 工具 | 一句话 | 形态 | 适合谁 |
| --- | --- | --- | --- |
| Codex 桌面版（含 ChatGPT） | OpenAI 的编程 Agent，有图形界面，能接第三方 API | 桌面 App，另有 CLI | 新生首选，点几下就能用 |
| Claude Code | Anthropic 的编程 Agent，终端里说话它改代码 | CLI | 习惯终端后当主力，理解大工程、跨文件改代码强 |
| DeepSeek Harness（dsh） | DeepSeek 官方开源 Agent 框架，插件化，桌面端开箱即用 | 桌面 App / CLI | 不想折腾代理、想低成本入门的人 |
| CC Switch | 不是 AI，是配置管家，一个界面管多个工具的配置 | 桌面 App | 所有人，免得手改配置文件改错标点 |

几点说明：

- ChatGPT 桌面版和 Codex 桌面版现在已经是同一个应用，装它就有聊天窗口，也能在设置里填第三方 API。不要再去找什么单独的 ChatGPT 客户端填 Key。
- Claude Code 的桌面版目前问题较多，新生优先用它的 CLI，或者先用 Codex 桌面版。
- dsh 用 DeepSeek 官方 Key 就行，去开放平台充几块钱能用很久，完全不需要代理，也不用接中转站。缺点是它还在开发者预览阶段，版本更新可能改配置，适合入门和折腾，不建议当唯一生产力工具。
- CC Switch 解决的是配置文件格式各不相同的问题：Claude Code 是 JSON，Codex 是 TOML，位置也不一样，手动改错一个标点就报 401。它统一管理、一键切换供应商，还能看用量和余额。注意它只是帮你写配置，本身不提供 AI 能力。

**新生推荐路线**，两条选一条起步，别一晚上全装一遍：

- 零门槛路线：装 dsh 桌面端，填 DeepSeek 官方 Key，立刻能用，全程不需要代理。
- 国外模型路线：配好 Clash 并打开 TUN，拿中转站 Key，用 CC Switch 配 Codex 桌面版，先跑通一个再扩展到 Claude Code。

不推荐新生一上来就买官方订阅，国内网络和支付都会卡你，现阶段也用不到那些独有能力，先用 API 按量付费试水，充值先充最小额度。

### 网络的三种机制，别混

这是新手最大的坑。能让程序走代理的方式有三种，互不相通：

| 机制 | 谁在用 | 例子 |
| --- | --- | --- |
| 操作系统代理设置 | 浏览器和多数图形界面应用 | Chrome、Edge |
| 环境变量 `HTTP_PROXY` / `HTTPS_PROXY` | 命令行工具 | git、npm、pip、各种 CLI Agent |
| TUN 模式（虚拟网卡） | 所有程序，一视同仁 | 全局接管 |

Clash 里的系统代理开关只写了第一套。所以会出现浏览器能上 Google、终端里 `git clone` 一直卡住的情况，不是网络坏了，是终端看不到那个设置。最省心的办法是系统代理和 TUN 两个都开，前面教程里强调 TUN 必须打开就是这个原因。

不想开 TUN 的话，可以给命令行手动设环境变量。Windows PowerShell 当前窗口有效：

```
$env:HTTP_PROXY="http://127.0.0.1:7890"
$env:HTTPS_PROXY="http://127.0.0.1:7890"
```

macOS / Linux / WSL：

```
export HTTP_PROXY=http://127.0.0.1:7890
export HTTPS_PROXY=http://127.0.0.1:7890
```

端口 7890 是 Clash 常见默认混合端口，改过设置就去 Clash 里看实际值。验证是否生效可以跑 `curl https://www.google.com -I`，能返回 200 就通了。

还有一条容易踩的：关机或重启前，先在 Clash 里断开代理。如果下次开机 Clash 没能正常启动，系统里还留着指向本地代理端口的设置，电脑会完全上不了网，连着 WiFi 所有网页都打不开。真遇到了，重新打开 Clash 再正常退出，或者去系统网络设置里关掉代理服务器。

判断要不要折腾代理也很简单：只用国产模型，不需要代理；要用 Claude、GPT、Gemini 这类国外模型，必须开代理加 TUN，否则可能连模型列表都刷不出来，更别说调用。看不到国外模型时先开代理和 TUN 再刷新页面，还不行试试全局模式，因为规则模式下有些域名会被判定为国内直连。

### 配置时最容易错的三件事

**第一，Base URL 带不带 `/v1`。** 同一家中转站，不同工具填的地址不一样：Claude 家的工具填域名本身，不带 `/v1`，因为它会自己拼后面的路径；OpenAI 家的 Codex 必须带 `/v1`。记一句口诀：Claude 家的不带，OpenAI 家的带。填反了是最高频的报错来源。

**第二，模型名必须和你买的分组匹配。** 在不支持这个模型的分组里填模型名，必然报模型不可用。正确做法是去服务商的模型列表页，找到你分组支持的模型，复制完整模型 ID，不要自己拼名字。创建令牌时如果有模型限制开关，建议关掉，限制了有时会引发未知异常。

**第三，官方登录和 API Key 会冲突。** 如果之前登录过官方账号，再配中转站 Key，可能出现配置看着对但不生效。Claude Code 可以先执行 `claude auth logout` 退出官方账号，再启用中转配置。

配之前可以先花 30 秒确认 Key 本身是好的，把问题范围缩小一半：用服务商控制台的测试功能，或者看报错类型。返回 401 是 Key 错了或没生效，403 多半是分组不对或网络被拦，卡住没反应或域名解析失败是网络问题。

### 报错排查思路

先记住，装不上、报错、配置半天没反应非常正常，不是你笨。排查顺序：先看现象属于哪一类，再动手改，别瞎改把好的配置改坏。

- **浏览器能上网，终端卡住**：只开了系统代理，没开 TUN。开 TUN 或设环境变量。
- **所有网页都打不开**：多半是关机前没断代理，代理指向不存在的本地端口。去系统设置关掉代理，或重开 Clash 正常退出。
- **401 / invalid_api_key**：Key 复制不全、已删除、余额为零，或者 Key 被发到了官方端点。特别注意报错信息里的请求地址，如果出现官方域名，说明配置没生效、请求发错了地方，先新建一个会话测试，旧会话可能沿用旧状态；还不行就完全退出应用重开，再核对 Base URL 和模型名。
- **模型不可用**：分组和模型名不匹配，去模型列表复制完整 ID。
- **命令找不到**：PATH 没更新，先重开终端，还不行检查 Node 版本或重装。
- **一直弹审批、转圈**：检查审批设置，理解审批的含义再调，不要无脑放开权限。
- **CC Switch 点检测报红**：有些服务商不接受检测请求，检测失败不代表配置错。保存启用后直接打开客户端发一句话验证，比如请只回复配置成功，能回复就说明整条链路通了。

还有个通用习惯：改完配置，Codex 这类工具要完全退出再重开，关窗口不算退出；Claude Code 一般不用重启。启动 Agent 时注意工作目录，它在哪个目录启动就把哪个目录当工作区，别在系统目录里启动。

### 怎么用才有效

- **先让它说方案，再让它动手。** 先说思路别改代码，确认没问题再让它按方案改。
- **一次只做一件事。** 把这个函数改好，比把整个项目优化一下有效得多。
- **给它具体的报错文字。** 不要只说报错了，把完整报错贴过去，这是最省时间的用法。
- **让它自己验证。** 加一句改完跑一遍，把结果贴出来。
- **核对它给的数字。** 寄存器地址、引脚定义、时序参数，一律回原厂手册核对，它会胡说。
- **定期看用量。** 知道自己花了多少钱；上下文快满时压缩一下，不然它会变笨。

几个立刻能用的场景：把学长的工程文件夹交给它，让它解释目录结构和入口流程；给它实验数据 CSV，让它写脚本画波形、算峰峰值和有效值；把编译器报错整段贴进去让它定位并修改。改完记得自己看一眼改了哪里，别闭眼点同意。

### 安全与学术诚信

**API Key 就是钱。** 不要发到群里，不要截图发出去，更不要写在代码里提交到 GitHub，有爬虫专门扫公开仓库里的密钥字符串，几分钟就会被盗刷。正确做法是放环境变量，或者放 `.env` 文件并立刻加进 `.gitignore`；每个项目用不同令牌，平台支持的话设额度上限。万一泄露，立刻去控制台删除那个令牌重新建，不要犹豫。

**Agent 会改你的文件、运行命令**，可能改坏工程，理论上也可能被恶意提示词诱导。唯一的后悔药是 Git：让 AI 改代码之前先提交一个还原点，改坏了能一键回到原样。审批弹窗是给你看的，不是给你点的，删除目录、管理员权限、强制推送这类操作看清楚再批，看不懂的命令先让 AI 解释。

**学术诚信是红线。** 课程作业直接交 AI 生成的代码或报告，多数学校认定为抄袭；考试和机考中使用是作弊；竞赛提交非本人成果可能取消资格；毕业论文用 AI 生成正文会被查重和检测发现。用 AI 解释概念、翻译手册、查语法和库函数、理解报错，这些一般没问题；生成代码框架再自己改、调试报错、润色报告这类灰色地带，提前问老师。判断标准很简单：你能不能在不看 AI 答案的情况下把这个东西给别人讲明白，能就是学到了，不能就是没学到。

最后提醒一句，代理只用于访问开发工具和查阅开源资料，遵守国家法律法规和学校网络管理规定。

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

