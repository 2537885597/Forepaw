# Changelog

本项目遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/) 风格，版本号遵循 [Semantic Versioning](https://semver.org/lang/zh-CN/)。

## [1.0.0] - 2026-12-27

首个公开版本：Forepaw（前前猫猫鼠标）。

### 新增

- **桌面猫猫**
  - 纯 GDI+ 矢量程序化绘制的 Q 版猫猫「前前」（黑英短），无位图素材、无第三方 UI 库；分层窗口（`WS_EX_LAYERED` + `UpdateLayeredWindow`）透明渲染、点击穿透、不抢焦点、不进任务栏。
  - 9 种动作：`sit` 坐下、`walk` 散步、`run` 奔跑、`swat` 挥爪、`drag` 推毛线球、`roll` 翻滚、`sleep` 打盹、`pet` 摸头、`meow` 喵叫；含待机呼吸、眨眼、耳朵抖动、尾巴摆动、爱心 / 音符 / Zzz / 落点涟漪等特效。
  - 桌面互动：跟随鼠标（近走远跑）、点击挥爪、按住拖动推毛线球（松手惯性滚动淡出）、滚轮喵叫、快速左右晃鼠标翻滚、静置打盹与唤醒。
  - 6 款内置皮肤：前前·黑英短（默认）、蓝蓝·蓝英短、小橘·橘猫、奶牛·奶牛猫、三花·三花猫、暹罗·暹罗猫；支持自定义皮肤（`skins/<id>/skin.json`，可继承内置皮肤并覆盖 14 项颜色 / 6 种花纹 / 4 种配饰 / 自定义音效）。
  - 合成音效：首次启动自动合成 `meow.wav` / `purr.wav` / `bell.wav`（22050 Hz 16-bit mono），默认静音，可在托盘菜单开启；皮肤可自带 `.wav`。
- **系统光标**
  - 把当前姿态渲染成 0.56× 猫猫图标并替换系统光标（普通/文本/手型/调整大小/十字等）；支持 S/M/L/XL 四档大小与 DPI 自适应。
  - 退出、取消开关、检测到前台全屏应用（可配置）时自动恢复；`Forepaw.exe --restore` 作为崩溃兜底；卸载器也会先恢复光标。
- **托盘与热键**
  - 托盘菜单：暂停/继续、皮肤子菜单、大小子菜单、声音、替换系统光标、显示落点标记、全屏时自动回避、开机自启动、插件子菜单（启用插件/允许插件脚本（预留）/重新加载/打开插件目录）、打开皮肤目录、重新加载皮肤、API 与 MCP 信息、退出。
  - 全局热键：`Ctrl+Alt+F` 摸头（爱心 + 呼噜），`Ctrl+Alt+P` 暂停/恢复；左键单击托盘图标摸头，双击显示 API 信息。
  - 单实例互斥（按数据目录区分，便于测试多实例）；`TaskbarCreated` 后自动重建托盘图标。
- **AI 生态**
  - 本地 HTTP API（`127.0.0.1:27531–27551`，`/health` 免鉴权，其余需 `X-Forepaw-Client: 1`）：`/v1/status`、`/v1/skins`、`/v1/config`、`/v1/plugins`、`/v1/events`、`/v1/action`、`/v1/say`、`/v1/companion`、`/v1/skins/select`、`/v1/skins/reload`、`/v1/plugins/reload`、`/v1/reload`、`/v1/pause`。
  - MCP Server（Streamable HTTP `POST /mcp`，支持批量与通知）：`initialize`、`ping`、`tools/list`、`tools/call`、`resources/list`、`prompts/list`；8 个工具 `forepaw_status` / `forepaw_action` / `forepaw_say` / `forepaw_companion` / `forepaw_skin` / `forepaw_skins` / `forepaw_config` / `forepaw_pause`。
  - stdio 桥接 `Forepaw.exe --mcp`：兼容换行分隔 JSON 与 `Content-Length` 帧，自动转发到运行实例，离线时静态响应 `initialize` / `tools/list`。
  - AI 伴侣状态：`thinking` / `working` / `done` / `error` / `idle`，把 Agent 的工作进度可视化到桌面猫猫。
  - 声明式插件系统：`plugins/<id>/plugin.json` 事件规则（say / action / sound），可选回环 webhook；动作白名单排除 `pause`/`resume`/`quit`；每帧效果预算防循环；v1 不执行脚本。
  - Skill：`skills/forepaw/SKILL.md` + `install-skill.ps1`（安装到 Claude Code / Codex，生成 MCP 配置片段并打印接入指引）。
  - 示例：`examples/skins/mint`、`examples/plugins/focus-buddy`。
- **安装与发布**
  - `Forepaw-Setup.exe`：单文件安装器（内嵌 zip 载荷，约 2.6 MB），支持 `--silent`、`--no-shortcuts`、`--no-launch`、`--dir=<path>`；安装到 `%LOCALAPPDATA%\Programs\Forepaw`，创建开始菜单/桌面快捷方式，注册 HKCU 卸载项（「设置 → 应用」可见）。
  - `Uninstall.exe`（内置于安装目录）：优雅退出/终止残留实例 → 恢复系统光标 → 只删除指向本安装的快捷方式 → 清理注册表与自启项 → 删除程序文件与自身（必要时延迟到重启）；`--silent`、`--purge`（一并删除 `%LOCALAPPDATA%\Forepaw` 用户数据）。
  - `Forepaw-Windows-x64.zip` 便携包与 `SHA256SUMS.txt` 校验文件。
  - `install.ps1`：在线安装（GitHub Release → 校验 SHA-256 → 静默安装）与 `-FromZip` 离线安装。
  - `build.ps1`：MSYS2 UCRT64 一键构建（自动探测工具链、非 ASCII 路径自动 `subst`、静态链接、生成图标/资源/便携包/安装器/校验和、`-Test` 跑测试）。
  - GitHub Actions 工作流（`.github/workflows/build.yml`）：push/PR 构建并测试，推送 `v*` 标签自动创建 Release 并上传产物。
- **质量**
  - `tests/test_core.cpp`：178 项单元测试（字符串/路径、JSON、配置、zip 路径穿越拦截、皮肤加载与继承、行为状态机事件队列、插件校验与分发、MCP JSON-RPC）。
  - `tests/integration.ps1`：76 项集成测试（headless 启动真实进程，覆盖鉴权、全部 HTTP 端点、错误码、事件流与插件规则触发、MCP、批量、stdio 桥接、优雅退出与 `server.json` 清理）。
  - 文档：`README.md`、`docs/API_MCP.md`、`docs/SKINS.md`、`docs/PLUGINS.md`、`docs/SECURITY.md`、`docs/CONTRIBUTING.md`。

### 设计说明

- 艺术风格参考 [SpaceX-Vision/CatCursor](https://github.com/SpaceX-Vision/CatCursor)，开发与安装体验参考 [qianyiai/KuroCat](https://github.com/qianyiai/KuroCat)；全部代码、美术、协议、安装器为原创重写，不包含两者代码或素材。
- 仅支持 Windows 10/11 x64；纯静态链接，无 VC 运行库 / .NET / Python / Electron 依赖。

[1.0.0]: https://github.com/2537885597/Forepaw/releases/tag/v1.0.0