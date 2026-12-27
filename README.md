# Forepaw · 前前猫猫鼠标

> **Forepaw** — 开源猫猫鼠标（Windows）。一只叫「前前」的黑英短，住在你的桌面上：跟着鼠标走、点击时挥爪、拖动时推毛线球、滚轮时喵一声、晃鼠标时翻滚、静置时打盹，还能把系统光标换成猫猫，并且可以被 AI（HTTP API / MCP / Skill / 插件）驱动成桌面伴侣。

[![release](https://img.shields.io/github/v/release/2537885597/Forepaw?include_prereleases&label=release)](https://github.com/2537885597/Forepaw/releases)
[![license](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-0078D6)
[![build](https://img.shields.io/github/actions/workflow/status/2537885597/Forepaw/build.yml?label=build)](https://github.com/2537885597/Forepaw/actions)

![Forepaw 动作与皮肤预览](assets/preview.png)

## 名字

黑英短猫猫叫 **前前**；猫的前爪英文是 **forepaw** —— 前前用前爪按着你的鼠标。项目名、可执行文件、API 与 MCP 服务名都叫 **Forepaw**。

## 特性

- **可爱自然的手绘感 Q 版猫猫**：纯 GDI+ 矢量程序化绘制（无任何位图素材、无第三方 UI 库），透明通道抗锯齿，16 ms 定时器驱动的流畅动画（实测约 40 fps）。
- **9 种动作**：坐下 `sit`、散步 `walk`、奔跑 `run`、挥爪 `swat`、推毛线 `drag`、翻滚 `roll`、打盹 `sleep`、摸头 `pet`、喵叫 `meow`。
- **6 款内置皮肤**：前前·黑英短（默认）、蓝蓝·蓝英短、小橘·橘猫、奶牛·奶牛猫、三花·三花猫、暹罗·暹罗猫；支持 **自定义皮肤**（`skins/<id>/skin.json` 继承内置皮肤并覆盖颜色/花纹/配饰/音效）。
- **真的能换系统光标**：用当前姿态渲染成 0.56× 的猫猫图标替换 Windows 系统光标（`SetSystemCursor`）；退出、取消勾选、全屏应用时自动恢复；崩溃兜底 `Forepaw.exe --restore`。
- **全屏自动回避**：检测到前台全屏（游戏/视频/演示）时自动隐藏并恢复系统光标，退出全屏后自动回来。
- **合成音效**：内置合成 `meow.wav` / `purr.wav` / `bell.wav`（22050 Hz 16-bit mono，自写 RIFF 合成），默认静音，可在托盘菜单打开；皮肤可自带 `.wav` 覆盖。
- **托盘菜单 + 全局热键**：`Ctrl+Alt+F` 摸头（冒爱心 + 呼噜），`Ctrl+Alt+P` 暂停/恢复。托盘菜单可切换皮肤 / 大小（S/M/L/XL）/ 声音 / 光标替换 / 落点标记 / 全屏回避 / 开机自启 / 插件 / 打开数据目录 / API 信息。
- **可扩展的 AI 生态**（这是 Forepaw 与普通桌宠最大的不同）：
  - **本地 HTTP API**（仅 `127.0.0.1`，默认端口 `27531`，需 `X-Forepaw-Client: 1` 请求头防网页跨站调用）；
  - **MCP Server**（Model Context Protocol，Streamable HTTP `/mcp` + `Forepaw.exe --mcp` stdio 桥接，内置 8 个工具）；
  - **Skill**：`skills/forepaw/SKILL.md`，一行脚本装进 Claude Code / Codex；
  - **声明式插件**：`plugins/<id>/plugin.json` 用事件规则（say / action / sound / 回环 webhook）扩展行为，不执行任意代码；
  - **AI 伴侣状态**：`thinking / working / done / error / idle`，让猫猫成为你 Agent 的可见进度指示器。
- **体积小、零运行时依赖**：单个静态链接的 `Forepaw.exe` ≈ **1.6 MB**；`Forepaw-Setup.exe`（含全部文档/示例/Skill）≈ **2.6 MB**；便携 zip ≈ **1.2 MB**。不依赖 .NET / Python / WebView / Electron / VC 运行库。
- **两种安装方式**：Windows Setup 安装包（`Forepaw-Setup.exe`，支持 `--silent` 静默安装、开始菜单与桌面快捷方式、写入「设置 → 应用」卸载项）和 PowerShell 安装（`install.ps1`，下载校验 SHA256 后安装，或 `-FromZip` 离线安装）。
- **完整测试**：178 项 C++ 单元测试 + 76 项 PowerShell 集成测试（headless 启动真实进程验证全部 HTTP / 事件与插件规则触发 / MCP / stdio 桥接 / 优雅退出）。

> 说明：Forepaw 的猫猫造型、状态机、渲染器、协议实现、安装器全部为本仓库原创重写；详见[致谢与参考](#致谢与参考)。

## 快速开始

系统要求：Windows 10 / 11 x64（Windows 8.1 未验证）。无需管理员权限，安装到当前用户目录。

### 方式一：Windows Setup 安装包（推荐）

从 [Releases](https://github.com/2537885597/Forepaw/releases/latest) 下载 `Forepaw-Setup.exe` 双击即可：

1. 安装到 `%LOCALAPPDATA%\Programs\Forepaw`（可用 `--dir=<路径>` 指定）；
2. 创建开始菜单与桌面快捷方式；
3. 在「设置 → 应用」注册卸载项，也可运行安装目录下 `Uninstall.exe`；
4. 安装完成后可直接运行 Forepaw。

```powershell
# 静默安装（脚本/CI 友好；不弹窗、不自动启动）
.\Forepaw-Setup.exe --silent
# 其他参数
.\Forepaw-Setup.exe --silent --no-shortcuts --no-launch --dir="D:\Apps\Forepaw"
```

### 方式二：PowerShell 安装

```powershell
# 一行安装最新 Release（下载 Forepaw-Setup.exe → 校验 SHA256 → 静默安装 → 启动）
irm https://raw.githubusercontent.com/2537885597/Forepaw/main/install.ps1 | iex

# 或者下载脚本后使用更多选项
pwsh -File .\install.ps1                       # 最新版
pwsh -File .\install.ps1 -Version v1.0.0       # 指定版本
pwsh -File .\install.ps1 -NoLaunch             # 装完不启动
pwsh -File .\install.ps1 -FromZip .\Forepaw-Windows-x64.zip   # 离线：直接解压便携包（不写注册表）
```

`install.ps1` 会从 GitHub Release 下载 `SHA256SUMS.txt` 并校验 `Forepaw-Setup.exe` 的 SHA-256，校验失败立即中止。

卸载：

```powershell
& "$env:LOCALAPPDATA\Programs\Forepaw\Uninstall.exe"           # 图形确认
& "$env:LOCALAPPDATA\Programs\Forepaw\Uninstall.exe" --silent  # 静默卸载（保留个人设置/皮肤）
& "$env:LOCALAPPDATA\Programs\Forepaw\Uninstall.exe" --silent --purge  # 连用户数据一并删除
```

卸载会先让 Forepaw 退出并恢复 Windows 默认系统光标，再删除程序文件、快捷方式、开始菜单与注册表项。个人数据（`%LOCALAPPDATA%\Forepaw`：配置、自定义皮肤、插件、音效）默认保留，加 `--purge` 才清除。

### 方式三：从源码构建

需要 [MSYS2](https://www.msys2.org/) UCRT64 工具链（`g++`、`windres`、zlib，安装包 `mingw-w64-ucrt-x86_64-gcc`、`mingw-w64-ucrt-x86_64-zlib`）+ PowerShell 5.1 及以上。脚本会自动探测 `D:\VScode\msys64\ucrt64\bin`、`C:\msys64\ucrt64\bin` 等常见路径，或设置环境变量 `FOREPAW_TOOLCHAIN=<bin 目录>`。

```powershell
pwsh -File .\build.ps1             # 产出 dist\Forepaw.exe、Forepaw-Setup.exe、Forepaw-Windows-x64.zip、SHA256SUMS.txt
pwsh -File .\build.ps1 -Test       # 同时跑单元测试 + 集成测试
pwsh -File .\build.ps1 -Clean      # 清理后重建
```

构建细节：静态链接（`-static -s`）、UCRT64、C++17；路径含非 ASCII 字符时脚本自动用 `subst` 映射到临时盘符绕开 GNU 汇编器限制。

## 玩法

启动后，前前会出现并跟随鼠标（猫的落点锚定在指针左下方一点点）：

| 操作 | 猫猫的反应 |
| --- | --- |
| 移动鼠标 | 近处慢慢走过去（`walk`），距离超过 300px 会小跑（`run`） |
| 左键单击 | 朝指针方向挥爪（`swat`）+ 落点涟漪 + 铃铛音（若开启声音） |
| 按住左键拖动 | 被拎起来推着毛线球跑，松手后毛线球带着惯性滚走淡出 |
| 滚轮 | 喵一声（`meow`）+ 音符 ♪♫ |
| 快速左右晃动鼠标（0.42s 内来回 ≥4 次） | 原地翻滚一圈（`roll`） |
| 静置 12 秒（可配 `sleepAfterSec`） | 趴下打盹（`sleep`，带 Zzz）；鼠标一动就醒来 |
| `Ctrl+Alt+F` 或左键单击托盘图标 | 摸头（`pet`）：开心闭眼、蹭蹭、冒爱心、呼噜声 |
| `Ctrl+Alt+P` | 暂停 / 恢复跟随 |
| 右键托盘图标 | 菜单：暂停、皮肤、大小、声音、替换系统光标、落点标记、全屏回避、开机自启、插件、打开皮肤目录、重新加载、API 与 MCP 信息、退出 |

当 AI 通过 API/MCP 驱动它时：`thinking` 会坐下抬头看天并显示思考气泡，`working` 绕着指针来回踱步，`done` 冒爱心转圈说“搞定啦”，`error` 委屈地喵一声，`idle` 恢复自由跟随。

## AI 接入（API / MCP / Skill / 插件）

Forepaw 运行时在 `http://127.0.0.1:27531`（端口范围 27531–27551，实际端口写在数据目录的 `server.json`）暴露接口。**除 `/health` 外都需要请求头 `X-Forepaw-Client: 1`**，且只监听回环地址。

```powershell
$h = "X-Forepaw-Client: 1"; $b = "http://127.0.0.1:27531"
curl.exe -s -H $h "$b/v1/status"
curl.exe -s -H $h -d '{"action":"roll"}' "$b/v1/action"
curl.exe -s -H $h -d '{"text":"你好呀，我是前前"}' "$b/v1/say"
curl.exe -s -H $h -d '{"state":"thinking","text":"让我想想…"}' "$b/v1/companion"
curl.exe -s -H $h -d '{"id":"juzi"}' "$b/v1/skins/select"
```

- **MCP**：HTTP 端点 `http://127.0.0.1:27531/mcp`（Streamable HTTP，JSON-RPC 2.0，支持批量与通知）；或 stdio：`"<安装目录>\Forepaw.exe" --mcp`。内置 8 个工具：`forepaw_status`、`forepaw_action`、`forepaw_say`、`forepaw_companion`、`forepaw_skin`、`forepaw_skins`、`forepaw_config`、`forepaw_pause`。即使 Forepaw 没在运行，stdio 桥接也能静态响应 `initialize` / `tools/list`，并在猫猫启动后自动恢复转发。
- **Skill**：`.\install-skill.ps1` 会把 `skills/forepaw/SKILL.md` 安装到 `~\.claude\skills\forepaw\` 与 `~\.codex\skills\forepaw\`，生成 MCP 配置片段到 `~\.forepaw\mcp-clients\`，并打印可粘贴的配置：

  ```powershell
  # Claude Code
  claude mcp add forepaw -- "C:\Users\<你>\AppData\Local\Programs\Forepaw\Forepaw.exe" --mcp
  # Codex（~/.codex/config.toml）
  [mcp_servers.forepaw]
  command = "C:\\Users\\<你>\\AppData\\Local\\Programs\\Forepaw\\Forepaw.exe"
  args = ["--mcp"]
  # Cursor（~/.cursor/mcp.json）
  { "mcpServers": { "forepaw": { "url": "http://127.0.0.1:27531/mcp", "headers": { "X-Forepaw-Client": "1" } } } }
  ```
- **插件**：把示例复制到 `%LOCALAPPDATA%\Forepaw\plugins\`（或托盘菜单打开插件目录），在菜单里「重新加载插件」或 `POST /v1/plugins/reload`。
- **自定义皮肤**：复制 `examples\skins\mint` 到 `%LOCALAPPDATA%\Forepaw\skins\`，在托盘菜单「重新加载皮肤」或 `POST /v1/skins/reload`。

完整参考：

- [docs/API_MCP.md](docs/API_MCP.md) — HTTP API、MCP 工具、错误码、事件名、stdio 桥接
- [docs/SKINS.md](docs/SKINS.md) — 皮肤 JSON 字段、花纹/配饰、音效、模板
- [docs/PLUGINS.md](docs/PLUGINS.md) — 插件规则、事件、限制、webhook
- [docs/SECURITY.md](docs/SECURITY.md) — 本地 API 安全模型、光标替换风险与恢复
- [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md) — 构建、测试、代码结构、提交规范
- [skills/forepaw/SKILL.md](skills/forepaw/SKILL.md) — 给 AI Agent 的 Skill

## 数据目录

`%LOCALAPPDATA%\Forepaw`（可用 `--data-dir <dir>` 或环境变量 `FOREPAW_DATA_DIR` 覆盖；测试时用独立目录可实现多实例并存）：

```
%LOCALAPPDATA%\Forepaw\
├── config.json              # 设置（皮肤、大小、声音、光标开关、全屏回避、自启、sleepAfterSec…）
├── server.json              # 运行时文件：{"port":27531,"pid":1234,"version":"1.0.0"}，退出时删除
├── skins\
│   ├── _template\skin.json  # 自动生成的皮肤模板
│   └── <id>\skin.json       # 你的自定义皮肤（id 必须与文件夹同名），可附带 meow.wav 等
├── plugins\
│   └── <id>\plugin.json     # 你的插件（id 必须与文件夹同名）
└── sounds\
    ├── meow.wav / purr.wav / bell.wav   # 首次启动自动合成的默认音效
```

`config.json` 默认值：

```json
{
  "skin": "qianqian",
  "size": "m",
  "sounds": false,
  "replaceCursor": true,
  "showMarker": true,
  "fullscreenRestore": true,
  "autostart": false,
  "pluginsEnabled": true,
  "allowPluginScripts": false,
  "sleepAfterSec": 12
}
```

`size` 与缩放：`s`=0.8×、`m`=1.0×、`l`=1.25×、`xl`=1.5×（按系统 DPI 折算，100% 缩放时 `m` 的 1 个设计单位 = 0.8 像素）。

## 命令行参数

```
Forepaw.exe [选项]
  --no-pointer       不替换系统光标（只显示桌面猫猫）
  --headless         无托盘/热键/鼠标钩子的精简模式（测试用，API 仍可用）
  --silent           静默（单实例已运行时不弹提示框；安装器/自启动传入）
  --autostart        接受并忽略（写入 HKCU Run 的自启动参数）
  --data-dir <dir>   使用指定数据目录（也支持 --data-dir=<dir>）
  --restore          仅恢复 Windows 默认系统光标后退出（光标被异常残留时的兜底）
  --quit             让正在运行的 Forepaw 优雅退出并恢复系统光标
  --mcp              以 MCP stdio 桥接模式运行（把 stdin 的 JSON-RPC 转发到本机运行实例）
  --version          显示版本号
  --help             显示帮助
```

> GUI 子系统程序默认没有控制台；`--version` / `--help` / `--quit` 会附加到调用它的终端（`AttachConsole`）输出文本。

## 仓库结构

```
Forepaw/
├── src/
│   ├── main.cpp                 # wWinMain：参数解析、单实例互斥、GDI+ 生命周期
│   ├── app/                     # app.h/.cpp：编排层（托盘、钩子、热键、渲染调度、API 路由、配置应用）
│   ├── core/                    # common（字符串/路径/时间）、json、config、zip（安全解压）、http_client
│   ├── cat/                     # skin（皮肤注册表）、art/art_side（矢量绘制）、poster（预览海报）
│   │                            # behavior（行为状态机）、sound（WAV 合成与播放）
│   ├── platform/                # layered（WS_EX_LAYERED 分层窗口）、pointer（SetSystemCursor 替换/恢复）
│   ├── ext/                     # http_server（127.0.0.1 HTTP 服务）、mcp（JSON-RPC/MCP/stdio 桥）、plugins
│   ├── app.rc / app.manifest    # 图标、版本信息、版本清单（PerMonitorV2 DPI）
│   └── app/resource.h
├── installer/                   # setup.cpp（安装器桩，内嵌 zip 载荷）、uninstall.cpp
├── tools/                       # make_icon.cpp（生成 app.ico）、pack_payload.cpp（zip 打包）、demo_poster.cpp（预览图）
├── tests/                       # test_core.cpp（单元测试）、integration.ps1（集成测试）
├── skills/forepaw/SKILL.md      # AI Skill
├── examples/                    # 示例皮肤 mint、示例插件 focus-buddy
├── docs/                        # API_MCP / SKINS / PLUGINS / SECURITY / CONTRIBUTING
├── assets/                      # preview.png、app.ico
├── build.ps1 / install.ps1 / install-skill.ps1
├── .github/workflows/build.yml  # CI：构建 + 测试；打 v* 标签自动发布 Release
├── CHANGELOG.md / LICENSE
```

## 设计要点

- **零第三方依赖**：除 Windows 自带 DLL（gdiplus、user32、shell32、winmm、ws2_32 等）外，仅静态链接 MSYS2 的 libstdc++/libgcc 与 zlib；没有 JSON 库、没有 HTTP 库、没有 UI 框架。
- **分层窗口渲染**：`UpdateLayeredWindow` + 32bpp DIB + GDI+ 每帧重绘，无边框、点击穿透、不抢焦点、不进任务栏（托盘图标代替）。
- **低层鼠标钩子**：`WH_MOUSE_LL` 只观察不拦截（永远 `CallNextHookEx`），消息节流后 PostMessage 回 UI 线程，不拖慢系统鼠标。
- **行为状态机**（`src/cat/behavior.cpp`）：Idle / 走动 / 瞬态动作（挥爪、翻滚、摸头、喵叫）/ 持续动作（坐下、散步、奔跑、推毛线、打盹）/ AI 伴侣状态（思考、工作）/ 拖拽 / 冻结暂停；对外产出 `BehaviorFrame`（姿态 Pose + 特效 FxView + 位置 + 毛线球 + 事件列表）。
- **光标替换**：把当前姿态渲染到 0.56× 的小画布，生成带 AND 掩码的彩色图标并 `SetSystemCursor` 替换全部系统光标（普通、文本、手型、调整大小等）；用 `CopyIcon` 保存原始句柄，退出 / 关闭开关 / 全屏 / 会话结束时 `SetSystemCursor` 恢复并 `SystemParametersInfo(SPI_SETCURSORS)` 兜底。
- **本地服务**：`src/ext/http_server.cpp` 用 Winsock `select` 在一个线程里顺序处理请求，`SO_EXCLUSIVEADDRUSE` 独占端口，只接受 loopback 对端；需要访问 UI 状态的请求通过 `PostMessage` 投递到 UI 线程并带 2.8s 超时（避免死锁，超时返回 503）。
- **MCP**：`src/ext/mcp.cpp` 实现 JSON-RPC 2.0 的 `initialize`（回显 `protocolVersion`，返回 `capabilities.tools` 与 `serverInfo.name="forepaw"`）、`ping`、`tools/list`、`tools/call`、`resources/list`、`prompts/list` 与标准错误码（-32700 / -32600 / -32601 / -32602）；stdio 桥接同时兼容换行分隔 JSON 与 `Content-Length` 帧。

## 致谢与参考

- 艺术风格参考：[SpaceX-Vision/CatCursor](https://github.com/SpaceX-Vision/CatCursor) —— 学习它 Q 版猫猫的可爱比例、配色与动作表现力；Forepaw 的造型、配色、皮肤与动画均为重新设计并用 GDI+ 矢量重新实现，**不包含**其代码或素材。
- 开发风格与安装体验参考：[qianyiai/KuroCat](https://github.com/qianyiai/KuroCat) —— 学习「小体积单文件 + Setup 安装包 + PowerShell 安装 + 可扩展生态」的产品形态；Forepaw 的代码、协议、安装器均为独立重写，**不包含**其代码。
- 猫猫「前前」：一只黑色英国短毛猫。

## License

[MIT](LICENSE) © 2026 Forepaw contributors