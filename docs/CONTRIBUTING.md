# 参与贡献（Contributing）

感谢你愿意帮助 Forepaw 变得更好！无论是修 bug、加皮肤、写插件示例、改文档还是提建议都欢迎。

## 开发环境

- **系统**：Windows 10 / 11 x64
- **工具链**：[MSYS2](https://www.msys2.org/) UCRT64（`g++` 15.x、`windres`、`zlib`）——在 MSYS2 里执行：

  ```bash
  pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-zlib
  ```

- **PowerShell**：5.1 或 7+（推荐 `pwsh`）
- 无需 Visual Studio、CMake、Node.js 或任何包管理器；项目**零第三方运行时库**，请保持这一原则（新依赖需在 PR 中充分说明理由）。

## 构建与测试

```powershell
pwsh -File .\build.ps1              # 完整构建：Forepaw.exe、Uninstall.exe、zip、Forepaw-Setup.exe、SHA256SUMS.txt
pwsh -File .\build.ps1 -SkipInstaller   # 只构建主程序与便携 zip（更快）
pwsh -File .\build.ps1 -Test        # 构建后跑单元测试（178 项）+ 集成测试（76 项）
pwsh -File .\build.ps1 -Clean       # 清理后重建
```

- 工具链不在默认路径时，设置 `FOREPAW_TOOLCHAIN` 为 `g++.exe` 所在目录。
- 工程路径含中文/非 ASCII 字符时 `build.ps1` 会自动 `subst` 到临时盘符，不需要手动处理。
- 产物都在 `dist/`（已被 `.gitignore` 忽略）。

单独运行测试：

```powershell
pwsh -File .\tests\integration.ps1 -Exe .\dist\Forepaw.exe    # 启动 headless 实例（独立临时数据目录，不碰你的真实设置与系统光标）
.\dist\test_core.exe                                          # 单元测试
```

> 集成测试使用 `--no-pointer --headless --silent --data-dir <临时目录>`，不会替换系统光标、不安装托盘、不注册热键，也不会访问你的 `%LOCALAPPDATA%\Forepaw`。

## 代码结构

| 目录 | 职责 | 关键约束 |
| --- | --- | --- |
| `src/core/` | 字符串/路径/文件（common）、JSON（json）、配置（config）、zip 安全解压（zip）、回环 HTTP 客户端（http_client） | 不依赖 Win32 GUI；纯逻辑保持可单测 |
| `src/cat/` | 皮肤（skin）、矢量绘制（art / art_side / art_internal / poster）、行为状态机（behavior）、音效（sound） | `art` 只用 GDI+ 设计坐标（`kCanvasW=320`、`kCanvasH=264`、锚点 `(160,216)`） |
| `src/platform/` | 分层窗口（layered）、系统光标替换（pointer） | 所有 GDI/Win32 句柄必须成对释放；光标必须可恢复 |
| `src/ext/` | HTTP 服务（http_server）、MCP（mcp）、插件（plugins） | 仅监听回环；所有解析必须做边界检查 |
| `src/app/` | 应用编排（app.h/app.cpp）、资源（resource.h、rc、manifest）、`main.cpp` | UI 线程只通过 `PostMessage` 接收外部请求 |
| `installer/` | `setup.cpp`（安装器桩，嵌入 zip 载荷）、`uninstall.cpp` | 只写 HKCU 与用户目录；不请求管理员权限 |
| `tools/` | `make_icon.cpp`（生成 ico）、`pack_payload.cpp`（zip 打包）、`demo_poster.cpp`（生成 `assets/preview.png`） | 开发工具，不进入发布 zip |
| `tests/` | `test_core.cpp`、`integration.ps1` | 新增功能请补测试 |
| `docs/`、`skills/`、`examples/` | 用户文档、AI Skill、示例皮肤/插件 | 修改行为/接口/字段时同步更新 |

## 编码约定

- C++17；遵循现有风格：`fp` 命名空间、2 空格缩进、`lowerCamel_` 成员、`PascalCase` 函数/类型、`k` 前缀常量、UTF-8 源文件；
- 所有面向用户的文本（托盘、气泡、安装器）使用中文；标识符、JSON 键、API 路径、注释中的代码符号用英文；
- 字符串一律按 UTF-8 处理（`std::string` 存 UTF-8，跨 Win32 API 边界时 `Widen` / `Narrow`）；对外部输入（JSON、zip、HTTP、插件、皮肤）必须校验长度与格式；
- 绘制代码只使用设计坐标，由 `Graphics::ScaleTransform` 统一缩放；不要引入位图素材；
- 不引入任何会发起外网请求的代码；不要修改用户的系统设置（光标除外，且必须可恢复）；
- 新增 Win32 API 时注意单文件编译告警（`-Wall -Wextra` 应保持零告警）。

## 提交规范

采用 [Conventional Commits](https://www.conventionalcommits.org/) 风格（参考仓库历史）：

```
feat(art): procedural GDI+ cat renderer, skin system and preview poster
fix(cursor): restore default cursors when a fullscreen app is detected
docs(api): document MCP tools/call error codes
feat(plugin): support companion-state filter in rules
```

常用 scope：`core`、`cat`、`art`、`behavior`、`platform`、`ext`、`api`、`mcp`、`plugin`、`skin`、`app`、`installer`、`build`、`docs`、`ci`。一个提交只做一件事，便于回退。

## 修改指引

- **新增动作**：`src/cat/art.h` 的 `Anim` 枚举 → `AnimName` / `AnimFromName` → `art.cpp` / `art_side.cpp` 绘制 → `behavior.cpp` 触发与持续逻辑 → `mcp.cpp` 的 `forepaw_action` schema 枚举 → `docs/API_MCP.md`、`skills/forepaw/SKILL.md` → 更新 `tools/demo_poster.cpp` 重新生成预览图。
- **新增内置皮肤**：`src/cat/skin.cpp` 的 `BuiltinSkins()`，并更新 `docs/SKINS.md`、README 表格。
- **新增 HTTP 端点 / MCP 工具**：`src/app/app.cpp` 的 `ExecOp` / `ExecOnUi` 与 `src/ext/mcp.cpp` 的 `BuildTools` / `tools/call`；保持「未知路由 404、未知方法 -32601、未知工具 -32602」；同步 `docs/API_MCP.md`、`skills/forepaw/SKILL.md` 并补 `tests/integration.ps1` 与 `tests/test_core.cpp`。
- **重新生成预览海报**：

  ```powershell
  $env:Path = "D:\VScode\msys64\ucrt64\bin;" + $env:Path
  g++ -std=c++17 -O2 -Isrc tools\demo_poster.cpp src\cat\skin.cpp src\cat\art.cpp src\cat\art_side.cpp src\cat\poster.cpp src\core\common.cpp src\core\json.cpp -lgdiplus -lole32 -luuid -lgdi32 -o dist\demo_poster.exe
  .\dist\demo_poster.exe assets\preview.png
  ```

- **修改安装器/打包**：重新跑 `build.ps1`，并至少手动验证一次静默安装 → 启动 → 卸载（参考 `.github/workflows/build.yml` 的步骤）。

## Pull Request 检查清单

- [ ] `pwsh -File .\build.ps1 -Test` 全部通过（单元 178+ 项、集成 76+ 项，新增功能有对应测试）
- [ ] 无新增编译告警；无新增第三方运行时依赖
- [ ] 涉及界面/美术的改动：附上 `assets/preview.png` 或截图
- [ ] 涉及 API/MCP/皮肤/插件字段：文档与 `skills/forepaw/SKILL.md` 已同步
- [ ] 涉及光标/安装/注册表：说明恢复与卸载路径，手动验证过 `--restore` 与 `Uninstall.exe`
- [ ] `git log` 提交信息符合 Conventional Commits，改动范围清晰

## 报告问题与安全漏洞

- 普通 bug / 功能建议：使用 GitHub Issues，附带 Windows 版本、Forepaw 版本（`Forepaw.exe --version`）、复现步骤，以及 `/v1/status` 输出（注意隐去用户名路径）。
- **安全漏洞**：请不要公开开 Issue，使用 GitHub 仓库的 Security → Report a vulnerability（Security Advisory）私下联系维护者。

## 许可

提交贡献即表示你同意以 [MIT License](../LICENSE) 授权你的贡献。