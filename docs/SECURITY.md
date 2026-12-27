# 安全与隐私说明

Forepaw 是一个**本地桌面工具**：没有账号、没有遥测、不发起任何出站网络连接（除了插件 webhook 指向回环地址时发往 `127.0.0.1` / `localhost`）。本文档说明它的信任边界与已知风险。

## 1. 本地 HTTP / MCP 服务

- 服务器只绑定 `127.0.0.1`（`SO_EXCLUSIVEADDRUSE` 独占端口），并在 accept 后校验对端地址必须是回环地址；局域网内其他设备无法连接。
- 除 `GET /health` 外，所有请求必须带自定义请求头 `X-Forepaw-Client: 1`，否则返回 `403`。
  - 浏览器页面跨域发送自定义头会触发 CORS 预检（`OPTIONS`），而 Forepaw **不返回任何 CORS 头**，预检必然失败；因此网页（包括恶意广告 iframe）无法静默调用 API 读取状态或操纵桌宠。
  - 同机运行的本地程序（任何语言）只要能访问 `127.0.0.1` 就可以带这个头调用——**这层头不是本机认证**，它只防浏览器跨站请求。请把它当作「同一用户会话内的本地 IPC」，不要在多人共用的 Windows 账户下运行不受信任的本地程序。
- 输入限制：请求头 ≤ 16 KB（超限 `431`）、请求体 ≤ 64 KB（超限 `413`）、请求行/头解析失败返回 `400`，所有响应带 `X-Content-Type-Options: nosniff` 与 `Cache-Control: no-store`。
- 请求处理在独立的服务线程中顺序执行；涉及 UI 状态的操作通过 `PostMessage` 交给 UI 线程并等待最多 2.8 秒，超时返回 `503`，不会死锁。
- 资源上限：事件日志最多 80 条；`say` 文本最多 160 字节；动作 `duration` 夹在 0–600 秒；`sleepAfterSec` 夹在 4–600 秒。
- `X-Forepaw-Client` 的值是公开常量，不是密钥。**不要把 API 端口通过端口转发暴露到公网。**

## 2. 系统光标替换

- 开启「把系统光标换成猫猫」（默认开启）后，Forepaw 使用 `SetSystemCursor` 替换系统光标方案（普通、文本、手型、调整大小、十字等），这会影响当前会话中所有程序的光标外观。
- 恢复时机：
  - 正常退出（托盘菜单「退出」、`/v1/action {"action":"quit"}`、`Forepaw.exe --quit`、注销/关机 `WM_ENDSESSION`）→ 自动恢复原始光标；
  - 在托盘菜单取消勾选「把系统光标换成猫猫」或 `POST /v1/config {"replaceCursor":false}` → 立即恢复；
  - 检测到前台全屏应用且 `fullscreenRestore` 开启 → 临时恢复，退出全屏后重新应用；
  - 启动参数 `--no-pointer` 或 `/v1/status` 中 `cursorEnabled=false` 时完全不触碰光标。
- **异常退出兜底**：如果进程被任务管理器强杀或崩溃，Windows 可能保留被替换的光标，直到注销/重启或手动恢复。此时运行：

  ```powershell
  & "$env:LOCALAPPDATA\Programs\Forepaw\Forepaw.exe" --restore
  ```

  等价于「设置 → 鼠标 → 其他鼠标选项 → 指针 → 使用默认值」，也可用注册表方案重置。卸载程序 `Uninstall.exe` 也会先执行这一步。
- 替换前 Forepaw 会用 `CopyIcon` 快照原始句柄，只在本进程内保存；不写注册表、不改系统指针方案。

## 3. 安装器、更新与完整性

- 安装器 `Forepaw-Setup.exe` 与卸载器 `Uninstall.exe` 只写入当前用户范围：
  - `%LOCALAPPDATA%\Programs\Forepaw`（默认安装目录，可用 `--dir=<path>` 修改）；
  - `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\Forepaw`（「设置 → 应用」条目）；
  - 开始菜单 `…\Start Menu\Programs\Forepaw\Forepaw.lnk` 与桌面 `Forepaw.lnk`（`--no-shortcuts` 可跳过）；
  - 卸载器只删除**指向本安装目录的** `.lnk`（读取快捷方式目标做比对），不会误删同名无关快捷方式。
- **不请求管理员权限**（`requestedExecutionLevel=asInvoker`）；不会写 `HKLM`、不会注册服务。
- 开机自启（默认关闭）只写入 `HKCU\…\Run\Forepaw = "<exe>" --autostart`，关闭开关即删除。
- 发布完整性：每个 Release 附带 `SHA256SUMS.txt`；`install.ps1` 会强制校验 `Forepaw-Setup.exe` 的 SHA-256，不匹配立即中止。GitHub Actions 构建日志与 Release 资产可追溯（见 `.github/workflows/build.yml`）。
- 内嵌载荷解压使用自研 zip 解析：拒绝绝对路径、盘符、`..` 路径穿越（发现即整体失败并中止安装）；解压总量上限 128 MB；只写目标目录下的普通文件，不写可执行权限以外的属性。
- `install.ps1 -FromZip` 使用 PowerShell 自带的 `Expand-Archive`（同样会拦截部分异常路径，但请只对自己信任的 `Forepaw-Windows-x64.zip` 使用）。

## 4. 皮肤、插件与 Skill

- 皮肤与插件都是**纯数据**（JSON + 可选的皮肤 `.wav`）：
  - 插件**不执行任何脚本**（`script` 字段在 v1 中被忽略，`allowPluginScripts` 只是预留开关）；
  - 插件动作白名单排除了 `pause` / `resume` / `quit` 等控制指令；
  - 插件 webhook 只允许回环地址（`127.0.0.1` 或 `localhost`，端口 1024–65535），防止桌面事件外泄；
  - 皮肤音效文件名必须是纯文件名（不能含 `/` `\` `..`），且文件必须存在于皮肤目录内；
  - 所有 id 必须匹配 `[A-Za-z0-9_-]{1,48}` 且首字符非 `.`/`-`，加载时与目录名严格比对，杜绝路径逃逸。
- 插件效果每次 Tick 有 8 条预算，防止事件自激循环。
- `install-skill.ps1` 只写 `~\.claude\skills\forepaw\SKILL.md`、`~\.codex\skills\forepaw\SKILL.md`（已存在的同名文件先备份为 `.bak`）与 `~\.forepaw\mcp-clients\` 下的配置片段；**不会自动修改** Claude Desktop / Cursor / Codex 的现有配置，只打印让你自己粘贴的片段。

## 5. 隐私

- Forepaw 不收集、不上传任何数据。网络相关代码只有：`src/ext/http_server.cpp`（仅监听回环）与 `src/core/http_client.cpp`（只连接 `127.0.0.1`，用于 `--quit`、MCP stdio 桥接、插件 webhook）。
- 鼠标钩子（`WH_MOUSE_LL`）只在本进程内观察按键与坐标用于触发动画，不记录、不落盘、不拦截事件（永远调用 `CallNextHookEx`）。
- 配置、皮肤、插件、事件日志（内存，最多 80 条，退出即消失）全部存放在 `%LOCALAPPDATA%\Forepaw`，卸载时默认保留，`--purge` 可一并删除。

## 6. 已知限制

- 不在沙箱中运行；与其他桌面程序一样，拥有当前用户权限。
- 多显示器 / 高 DPI 混合缩放（如 150% + 100% 双屏）按系统主 DPI 折算，跨屏移动时猫猫可能轻微缩放不一致（`supportedOS` 声明了 Windows 10/11，`dpiAwareness=PerMonitorV2`）。
- 全屏检测基于「前台窗口无标题栏且覆盖所在显示器」，个别无边框全屏应用或独占全屏游戏可能表现不同；如遇干扰，可在托盘菜单关闭「全屏时自动回避」。
- 安全审计：本仓库没有经过第三方安全审计；发现漏洞请通过 GitHub Security Advisory 私下报告（见 [CONTRIBUTING.md](CONTRIBUTING.md)）。