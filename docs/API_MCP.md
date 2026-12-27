# Forepaw HTTP API 与 MCP 参考

Forepaw 运行时会在 `http://127.0.0.1:<port>` 提供本地接口，默认端口 `27531`，被占用时顺延到 `27551`。实际端口写在数据目录的 `server.json`：

```json
{ "port": 27531, "pid": 1234, "version": "1.0.0" }
```

退出时 `server.json` 会被删除。`--data-dir <dir>` 可指定独立数据目录（测试/多实例）。

## 安全约定（务必先读）

| 项目 | 规则 |
| --- | --- |
| 监听地址 | 只绑定 `127.0.0.1`，拒绝非回环对端 |
| 防跨站请求头 | 除 `GET /health` 外，所有请求必须带 `X-Forepaw-Client: 1`，否则 `403` |
| CORS | **不返回**任何 `Access-Control-Allow-*` 头；浏览器页面无法携带自定义头跨域调用（预检不会被放行） |
| 请求体 | ≤ 64 KB；请求头 ≤ 16 KB；超过分别返回 `413` / `431` |
| 超时 | 连接读写 4 s；等待 UI 线程 2.8 s，超时返回 `503 {"ok":false,"error":"Forepaw is busy"}` |
| 缓存 | 所有响应带 `Cache-Control: no-store`、`X-Content-Type-Options: nosniff`、`Connection: close` |

> 这层防护用于阻止网页在用户不知情时操纵桌宠或读取状态；它不是对抗本机恶意软件的沙箱。详见 [SECURITY.md](SECURITY.md)。

## HTTP 端点

### 公共

| 方法 | 路径 | 请求头 | 说明 |
| --- | --- | --- | --- |
| GET | `/health` | 不需要 | `{"ok":true,"name":"Forepaw","version":"1.0.0"}`，用于探活 |

### 读取

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| GET | `/v1/status` | 运行状态（见下） |
| GET | `/v1/skins` | 皮肤列表：`{"ok":true,"skins":[{"id","name","desc","builtin","pattern","accessory","active"}]}` |
| GET | `/v1/config` | 当前配置：`{"ok":true, ...config}` |
| GET | `/v1/plugins` | 插件列表与警告：`{"ok":true,"plugins":[{"id","name","version","description","enabled","rules","webhook","script"}],"warnings":[...]}` |
| GET | `/v1/events` | 最近事件（最多 80 条）：`{"ok":true,"events":[{"event":"...","t":1766000000000, ...}]}` |

`/v1/status` 响应字段：

```json
{
  "ok": true, "name": "Forepaw", "version": "1.0.0", "tagline": "开源猫猫鼠标 · 前前",
  "dataDir": "C:\\Users\\me\\AppData\\Local\\Forepaw",
  "port": 27531, "paused": false,
  "x": 739.0, "y": 446.0,              // 猫猫锚点（屏幕物理像素，前爪落点）
  "anim": "sit",                       // 当前视觉动作：sit/walk/run/swat/drag/roll/sleep/pet/meow
  "companion": "idle",                 // idle/thinking/working/done/error（done/error 播完回到 idle）
  "bubble": "",                        // 当前气泡文字（没有则为空串）
  "skin": "qianqian", "skinName": "前前 · 黑英短", "skinsCount": 6,
  "size": "m", "scale": 1.0, "k": 0.8, "dpi": 96,
  "cursorEnabled": true,               // 配置开启且未禁用光标（--no-pointer 时为 false）
  "cursorReplaced": true,              // 系统光标此刻是否已被替换
  "fullscreen": false, "fps": 40.0,
  "pluginsEnabled": true, "pluginsCount": 0,
  "config": { ... },
  "endpoints": { "health": "...", "status": "...", "action": "...", "say": "...", "companion": "...",
                 "skins": "...", "config": "...", "plugins": "...", "events": "...", "mcp": "...",
                 "header": "X-Forepaw-Client: 1" }
}
```

### 写入（POST，JSON 对象请求体）

| 路径 | 请求体 | 说明 |
| --- | --- | --- |
| `/v1/action` | `{"action":"roll"}`，可选 `"duration": 秒`（0–600） | 动作或控制指令，见下表 |
| `/v1/say` | `{"text":"你好呀","duration":3}` | 气泡说话；`text` 去除空白后不能为空，最多 160 字节（UTF-8 安全截断）；`duration` 默认 3，范围 0.8–14 |
| `/v1/companion` | `{"state":"thinking","text":"可选气泡"}` | AI 伴侣状态：`idle` / `thinking` / `working` / `done` / `error`；`text` 可选（`thinking`/`working` 持续显示气泡；`done`/`error` 默认“搞定啦！”/“呜…出错了”） |
| `/v1/skins/select` | `{"id":"lanlan"}` | 切换皮肤并保存到 `config.json`；未知 id 返回 400 |
| `/v1/config` | 任意部分字段，见下 | 修改并**持久化**配置；全部验证通过后才应用 |
| `/v1/skins/reload` | `{}`（可省略） | 重新扫描 `skins/`，重写 `_template`；当前皮肤失效则回退 `qianqian` |
| `/v1/plugins/reload` | `{}`（可省略） | 重新扫描 `plugins/` |
| `/v1/reload` | `{}` | 同时重载皮肤与插件 |
| `/v1/pause` | `{"paused":true}`（缺省 `true`） | 暂停 / 恢复跟随 |
| `/mcp` 或 `/v1/mcp` | JSON-RPC 2.0 | 见下文 MCP 章节（必须 POST，否则 405） |

`/v1/action` 的 `action` 取值：

| action | 类型 | 说明 |
| --- | --- | --- |
| `sit` `walk` `run` `drag` | 保持型 | 持续到 `duration` 秒；`duration` 省略或 0 表示一直保持，直到下一次动作/交互/状态变化。别名：`play` / `yarn` → `drag` |
| `sleep` | 保持型 | 同上；别名 `nap` → `sleep`。会显示 Zzz |
| `swat` `roll` `pet` `meow` | 瞬态 | 默认时长分别 0.34 / 0.86 / 1.55 / 0.64 秒；可用 `duration` 覆盖 |
| `pause` `resume` `reload` `quit` | 控制指令 | 暂停 / 恢复 / 重载皮肤与插件 / 让 Forepaw 退出（退出前恢复系统光标） |
| `pet` | — | 等同于触发热键摸头（冒爱心 + 呼噜声事件） |

`/v1/config` 可修改字段（全部可选，只传想改的）：

| 字段 | 类型 | 约束 / 默认 |
| --- | --- | --- |
| `size` | string | `s` \| `m` \| `l` \| `xl`（默认 `m`；其他值 → 400 `size must be s\|m\|l\|xl`） |
| `sounds` | bool | 默认 `false` |
| `replaceCursor` | bool | 默认 `true`；改 `false` 会立刻恢复系统光标 |
| `showMarker` | bool | 默认 `true`（点击/落点标记） |
| `fullscreenRestore` | bool | 默认 `true`（全屏应用时隐藏并恢复光标） |
| `autostart` | bool | 默认 `false`；改 `true` 会写 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\Forepaw` = `"<exe>" --autostart` |
| `pluginsEnabled` | bool | 默认 `true` |
| `allowPluginScripts` | bool | 默认 `false`；v1 中脚本不会被执行，仅切换后会重载插件并记录告警 |
| `sleepAfterSec` | number | 4–600，默认 12；越界会被夹到范围内 |
| `skin` | string | 必须是已有皮肤 id（等价于 `/v1/skins/select`） |

布尔字段传非布尔值会返回 400 `<key> must be a boolean`。

### 错误格式

- 业务错误：HTTP 400，`{"ok":false,"error":"<原因>"}`
- 未找到：HTTP 404，`{"ok":false,"error":"not found"}`
- 方法不允许：HTTP 405
- 请求体不是 JSON 对象：HTTP 400，`{"ok":false,"error":"request body must be a JSON object"}`
- 服务未就绪 / UI 忙：HTTP 503

## MCP（Model Context Protocol）

### 传输方式

1. **Streamable HTTP**：`POST http://127.0.0.1:27531/mcp`，请求头 `X-Forepaw-Client: 1`，`Content-Type` 任意（建议 `application/json`），响应为 `application/json`（非 SSE）。
   - 单个请求：返回 JSON-RPC 响应对象；
   - 通知（没有 `id`）：HTTP `202`，空响应体；
   - 批量数组：返回只包含非通知响应的数组；全部是通知时返回 `202` 空体。
2. **stdio 桥接**：`"<安装目录>\Forepaw.exe" --mcp`
   - 从 stdin 读 JSON-RPC，逐行输出 JSON（也兼容 LSP 风格的 `Content-Length:` 帧输入）；
   - 优先转发到 `DataDir()/server.json` 指向的运行实例的 `POST /mcp`；
   - Forepaw 未运行时降级为离线响应：`initialize`、`ping`、`tools/list`、`resources/list`、`prompts/list` 照常可用，`tools/call` 返回 `isError: true`（“Forepaw is not running. Start Forepaw.exe first.”）；猫猫启动后自动恢复转发；
   - 设置环境变量 `FOREPAW_DATA_DIR` 可以让桥接找到使用自定义数据目录的实例。

### 支持的方法

| JSON-RPC 方法 | 说明 |
| --- | --- |
| `initialize` | 回显请求里的 `protocolVersion`（缺省 `2025-03-26`）；返回 `capabilities.tools.listChanged=false`、`serverInfo={name:"forepaw", title:"Forepaw 猫猫鼠标", version}` 与中文 `instructions` |
| `notifications/initialized` 等通知 | 无 `id` 的消息一律不回复（HTTP 202 / stdio 不输出） |
| `ping` | 返回空对象 `{}` |
| `tools/list` | 返回下方 8 个工具及其 `inputSchema` |
| `tools/call` | 调用工具，见下 |
| `resources/list` | `{"resources":[]}` |
| `prompts/list` | `{"prompts":[]}` |

错误码：`-32700` Parse error（请求体不是合法 JSON）、`-32600` Invalid Request（非对象，或带 `id` 但缺 `method`）、`-32601` Method not found、`-32602` Invalid params / Unknown tool。HTTP 层的 `403` / `405` 是协议之外的前置拒绝。

### 工具列表（8 个）

所有工具都接受对象型 `arguments`（省略视为 `{}`）。成功时返回：

```json
{
  "content": [{ "type": "text", "text": "{\"ok\":true,\"result\":{...}}" }],
  "isError": false,
  "structuredContent": { "ok": true, "...": "..." }
}
```

失败时 `isError: true`，`content[0].text` 为 `{"ok":false,"error":"..."}`，没有 `structuredContent`。工具层的参数缺失（如 `forepaw_say` 没给 `text`）会以 `isError: true` 返回，而不会调用底层操作。

| 工具 | 参数（`required` 加粗） | 映射到底层操作 |
| --- | --- | --- |
| `forepaw_status` | 无 | `status` |
| `forepaw_action` | **`action`**：`sit` `walk` `run` `swat` `drag` `roll` `sleep` `pet` `meow`；可选 `duration`（number ≥ 0） | `action` |
| `forepaw_say` | **`text`**（string，建议 ≤ 160 字节）；可选 `duration`（0.8–14） | `say` |
| `forepaw_companion` | **`state`**：`idle` `thinking` `working` `done` `error`；可选 `text` | `companion` |
| `forepaw_skin` | **`id`** | `skin`（同 `/v1/skins/select`） |
| `forepaw_skins` | 无 | `skins` |
| `forepaw_config` | 任意组合：`size`、`sounds`、`replaceCursor`、`showMarker`、`fullscreenRestore`、`autostart`、`pluginsEnabled`、`allowPluginScripts`、`sleepAfterSec` | `config`（同 `/v1/config`，会持久化） |
| `forepaw_pause` | **`paused`**（boolean） | `paused=true` → `pause`，否则 `resume` |

示例（HTTP）：

```powershell
curl.exe -s -H "X-Forepaw-Client: 1" -d '{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"name\":\"forepaw_say\",\"arguments\":{\"text\":\"我写完啦！\"}}}' http://127.0.0.1:27531/mcp
```

（在 PowerShell 单引号字符串里不需要转义双引号：`-d '{"jsonrpc":"2.0",...}'`。）

### 客户端配置示例

Claude Code（stdio，推荐）：

```powershell
claude mcp add forepaw -- "C:\Users\<你>\AppData\Local\Programs\Forepaw\Forepaw.exe" --mcp
```

Claude Code（HTTP）：

```powershell
claude mcp add --transport http forepaw http://127.0.0.1:27531/mcp --header "X-Forepaw-Client: 1"
```

Cursor / 其他 MCP 客户端（`mcp.json`）：

```json
{
  "mcpServers": {
    "forepaw": {
      "url": "http://127.0.0.1:27531/mcp",
      "headers": { "X-Forepaw-Client": "1" }
    }
  }
}
```

Codex（`~/.codex/config.toml`）：

```toml
[mcp_servers.forepaw]
command = "C:\\Users\\<你>\\AppData\\Local\\Programs\\Forepaw\\Forepaw.exe"
args = ["--mcp"]
```

## 事件名

行为状态机与 API 触发的事件会进入 `/v1/events` 日志（上限 80 条），也用于驱动插件与 webhook：

| 事件 | 触发时机 |
| --- | --- |
| `click` | 指针左键短按（未拖动） |
| `swat` | 挥爪动作开始（点击或 `action: swat`） |
| `drag.start` / `drag.end` | 按住拖动开始 / 松开（毛线球滚出） |
| `roll` | 晃动鼠标或 `action: roll` 触发的翻滚 |
| `pet` | 摸头（热键 `Ctrl+Alt+F`、左键单击托盘图标、`action: pet`、MCP `forepaw_action pet`） |
| `meow` | 滚轮或 `action: meow` |
| `sleep` / `wake` | 进入打盹 / 被唤醒 |
| `action` + 动作名 | `TriggerAction` 触发的任意动作会连续发出两条事件：`"action"` 和动作名（`sit` `walk` `run` `swat` `drag` `roll` `sleep` `pet` `meow`） |
| `companion.thinking` `companion.working` `companion.done` `companion.error` `companion.idle` | 伴侣状态变化（`done`/`error` 是瞬时反馈，状态表里 `companion` 随后回到 `idle`） |
| `skin.changed`（附 `skin` 字段） | 切换皮肤 |
| `skins.reloaded` / `plugins.reloaded` | 重载完成 |
| `pause` / `resume` | 暂停 / 恢复 |
| `plugin.effect`（附 `plugin` 字段） | 某插件产生了一条效果（防循环预算内） |

`/v1/events` 中每条记录形如 `{"event":"skin.changed","t":1766000000000,"skin":"lanlan"}`（`t` 为 Unix 毫秒）。

## 兼容性提示

- 端口不固定：请先读 `server.json`（或 `GET /health` 扫 27531–27551），不要硬编码。
- 监听在 UI 线程之外顺序处理请求；如果 UI 线程卡住（例如正在显示模态对话框），API 会返回 `503 Forepaw is busy`，稍后重试即可。
- `quit` 之后 `/v1/status`、`/mcp` 不可用；`server.json` 与端口都会释放。