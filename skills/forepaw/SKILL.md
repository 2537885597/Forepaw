---
name: forepaw
description: Control Forepaw (前前), the open-source desktop cat cursor on Windows — make it sit, walk, run, swat, drag a yarn ball, roll, sleep, get petted, meow, say a short line, change skins, or mirror an AI companion state (thinking / working / done / error). Use when the user mentions 猫猫鼠标, Forepaw, 前前, asks you to "let the cat say/do something", wants a visible desktop companion for an AI agent, or wants a fun status indicator while you work.
---

# Forepaw — 桌面猫猫鼠标（前前）

Forepaw 是一只住在 Windows 桌面上的 Q 版黑英短猫猫（名字叫前前）。它会跟着鼠标走、点击时挥爪、拖动时推毛线球、滚轮时喵一声、晃鼠标时翻滚、静置时打盹，还能把鼠标指针变成猫猫造型。除了陪玩，它还是一个**可被 AI 驱动的桌面伴侣**：你可以让它说一句话、做个动作，或者用它来可视化你正在思考 / 工作 / 完成 / 出错。

## 何时使用

- 用户说“让猫猫……”“前前，……”“让桌面上的猫说一声 / 庆祝一下 / 去睡觉”，或提到 Forepaw、猫猫鼠标。
- 你正在执行一个较长的任务，想让用户**看到**进度：开始思考 → `thinking`，持续干活 → `working`，完成 → `done`，失败 → `error`，回到正常 → `idle`。
- 用户想把 Forepaw 接进别的 Agent / 脚本，询问 API、MCP、Skill、插件或皮肤。

不要滥用：普通问答不需要每次都调用；只在用户明确要求，或长任务的关键节点同步一次状态即可。气泡文字要短（≤ 40 个汉字），语气可爱、自然，别刷屏。

## 如何连接

Forepaw 运行时在本机 `http://127.0.0.1:27531`（端口范围 27531–27551，可用数据目录里的 `server.json` 查看）提供两种接口：

1. **MCP（推荐）** — 已有 8 个工具，直接调用即可：
   - Streamable HTTP：`http://127.0.0.1:27531/mcp`，请求头 `X-Forepaw-Client: 1`
   - stdio 桥接：`"<安装目录>\Forepaw.exe" --mcp`（离线也能 `initialize` / `tools/list`，运行时自动转发到已启动的猫猫）
2. **HTTP API** — 任何语言都能调（同样需要 `X-Forepaw-Client: 1`，`/health` 除外）。

如果当前会话里**没有** Forepaw 的 MCP 工具，可以用终端 `curl` 走 HTTP API（Windows 自带 curl.exe）：

```powershell
curl.exe -s -H "X-Forepaw-Client: 1" http://127.0.0.1:27531/v1/status
```

返回 `{"ok":false,...}` 或连接失败，说明 Forepaw 没在运行：告诉用户从开始菜单启动 Forepaw，或先执行 `& "$env:LOCALAPPDATA\Programs\Forepaw\Forepaw.exe"`。

## MCP 工具（名称 / 参数 / 效果）

| 工具 | 参数 | 效果 |
| --- | --- | --- |
| `forepaw_status` | 无 | 返回运行状态：当前动作 `anim`、伴侣状态 `companion`、皮肤、大小、端口、是否已替换系统光标等 |
| `forepaw_action` | `action`：`sit` `walk` `run` `swat` `drag` `roll` `sleep` `pet` `meow`；可选 `duration`（秒，0 或省略 = 默认/持续） | 让猫猫做指定动作。`sit/walk/run/sleep/drag` 会持续到 `duration`（或下一次动作/点击），`swat/roll/pet/meow` 是短动画 |
| `forepaw_say` | `text`（≤160 字节，建议 ≤40 汉字）；可选 `duration`（秒，默认 3） | 在猫猫头顶冒出对话气泡说一句话（UTF-8 超长会安全截断） |
| `forepaw_companion` | `state`：`idle` `thinking` `working` `done` `error`；可选 `text` | 同步 AI 伴侣状态：`thinking` 坐下抬头思考，`working` 绕鼠标踱步，`done` 开心冒爱心 + 气泡，`error` 委屈喵一声，`idle` 恢复自由活动 |
| `forepaw_skin` | `id`：`qianqian` `lanlan` `juzi` `naigai` `sanhua` `xianluo` 或自定义皮肤 id | 切换皮肤（前前·黑英短 / 蓝蓝·蓝英短 / 小橘·橘猫 / 奶牛·奶牛猫 / 三花·三花猫 / 暹罗·暹罗猫，以及 `skins/` 下的自定义皮肤） |
| `forepaw_skins` | 无 | 列出所有可用皮肤（含 `active` 标记） |
| `forepaw_config` | 任意组合：`size`(`s`/`m`/`l`/`xl`)、`sounds`、`replaceCursor`、`showMarker`、`fullscreenRestore`、`autostart`、`pluginsEnabled`、`allowPluginScripts`、`sleepAfterSec`(4–600) | 修改并保存配置（会写回 `config.json`）；返回最新配置 |
| `forepaw_pause` | `paused`：`true` / `false` | 暂停跟随（猫猫停在原地）/ 恢复 |

工具返回 `content[0].text` 是字符串化的 `{"ok":true,"result":{...}}` 或 `{"ok":false,"error":"..."}`，同时带 `structuredContent`。失败时 `isError=true`，请读取 `error` 并如实告诉用户，不要假装成功。

## 典型用法

**给用户一个可见的进度伴侣（最常用）：**

1. 开始分析/思考：`forepaw_companion {"state":"thinking","text":"让我想想…"}`
2. 长时间执行：`forepaw_companion {"state":"working","text":"正在写代码"}`（可间隔更新 `text`）
3. 成功：`forepaw_companion {"state":"done","text":"搞定啦！"}`
4. 失败：`forepaw_companion {"state":"error","text":"出错了，我看看…"}`
5. 收尾：`forepaw_companion {"state":"idle"}`

**互动彩蛋：**

- 用户说“庆祝一下”：`forepaw_action {"action":"roll"}` + `forepaw_say {"text":"转个圈圈庆祝！"}`
- 用户说“去睡吧”：`forepaw_action {"action":"sleep","duration":20}`
- 用户说“摸摸头 / 辛苦了”：`forepaw_action {"action":"pet"}`（冒爱心，呼噜声）
- 换装：“换一只橘猫” → `forepaw_skin {"id":"juzi"}`；不确定 id 先 `forepaw_skins`
- 调整：“把猫调大一点” → `forepaw_config {"size":"l"}`；“太吵了” → `forepaw_config {"sounds":false}`

## HTTP API 速查（MCP 不可用时）

所有 `/v1/*` 请求都要带 `-H "X-Forepaw-Client: 1"`；请求体是 JSON 对象。

```powershell
$h = "X-Forepaw-Client: 1"
$b = "http://127.0.0.1:27531"
curl.exe -s -H $h "$b/v1/status"
curl.exe -s -H $h -d '{"action":"roll"}' "$b/v1/action"
curl.exe -s -H $h -d '{"text":"你好呀，我是前前","duration":4}' "$b/v1/say"
curl.exe -s -H $h -d '{"state":"working","text":"正在查资料"}' "$b/v1/companion"
curl.exe -s -H $h -d '{"id":"lanlan"}' "$b/v1/skins/select"
curl.exe -s -H $h -d '{"size":"l"}' "$b/v1/config"
curl.exe -s -H $h -d '{"paused":true}' "$b/v1/pause"
curl.exe -s -H $h "$b/v1/events"
```

其他端点：`GET /health`（无需请求头）、`POST /v1/skins/reload`、`POST /v1/plugins/reload`、`POST /v1/action {"action":"quit"}`。
`/v1/action` 的 `action` 还接受控制指令：`pause`、`resume`、`reload`、`quit`。

MCP over HTTP 示例：

```powershell
curl.exe -s -H "X-Forepaw-Client: 1" -d '{"jsonrpc":"2.0","id":1,"method":"tools/list"}' "http://127.0.0.1:27531/mcp"
```

## 扩展（当用户想自定义时）

- **皮肤**：在数据目录 `%LOCALAPPDATA%\Forepaw\skins\<id>\skin.json` 写自定义皮肤（可 `"base":"qianqian"` 继承内置皮肤，再覆盖颜色/花纹/配饰/音效），然后在托盘菜单或 `POST /v1/skins/reload` 重载。模板见 `skins\_template\skin.json` 与 `examples\skins\mint\skin.json`。
- **插件**：在 `%LOCALAPPDATA%\Forepaw\plugins\<id>\plugin.json` 写事件规则（`on`: `click` `swat` `drag.start` `drag.end` `roll` `pet` `meow` `sleep` `wake` `companion.thinking` `companion.done` …），触发 `say` / `action` / `sound`，还可选回环 `webhook`（仅 `http://127.0.0.1:<port>`）。示例见 `examples\plugins\focus-buddy\plugin.json`；改完后 `POST /v1/plugins/reload` 或 `forepaw_config {"pluginsEnabled":true}` 后重载。
- **音效**：把 `meow.wav` / `purr.wav` / `bell.wav` 放进皮肤目录（`skin.json` 的 `soundMeow` 等字段可指定文件名）即可覆盖合成音，需在配置中开启 `sounds`。

## 注意事项

- 只操作本机正在运行的 Forepaw；不要尝试读取或修改 `config.json` 以外的用户文件，不要执行 `action: "quit"` 除非用户明确要求退出。
- 不要同时快速连发大量动作/气泡；一个关键节点一次状态同步即可。
- `forepaw_config` 会持久化配置（包括 `autostart` 开机自启）。只有用户明确要求时才改 `autostart`、`allowPluginScripts`。
- 如果返回 403，检查是否漏了 `X-Forepaw-Client: 1`；返回 503 `UI busy` 说明猫猫正忙，稍等重试一次即可。
- 更多细节：仓库 `docs/API_MCP.md`、`docs/SKINS.md`、`docs/PLUGINS.md`、`docs/SECURITY.md`。