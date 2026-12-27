# 插件（Plugins）

Forepaw 的插件是**声明式**的：一个文件夹 + 一个 `plugin.json`，用规则把「Forepaw 事件」映射成安全的内置效果（说话气泡 / 动作 / 音效）和可选的**回环 webhook** 通知。v1 **不执行任何脚本**（`plugin.json` 里的 `script` 字段只会被记录并产生一条告警），因此安装一个插件不需要信任它的代码。

## 目录与加载

```
%LOCALAPPDATA%\Forepaw\plugins\
└── <id>\
    └── plugin.json
```

- 一级子目录名即插件 id（字母、数字、`_`、`-`，1–48 字符，不能以 `.` 或 `-` 开头）；`plugin.json` 内的 `"id"` 必须与文件夹同名（省略时默认取文件夹名）；
- 目录按名字排序加载；`plugin.json` 读取上限 64 KB，每个插件最多 48 条规则；
- 解析失败的插件会被跳过并记入 `warnings`，不影响其他插件与程序运行；
- 修改后在托盘菜单「插件 → 重新加载插件」或 `POST /v1/plugins/reload` 生效；
- 在托盘菜单里取消「启用插件」或 `POST /v1/config {"pluginsEnabled":false}` 后，所有插件规则与 webhook 都不再触发。

示例：[`examples/plugins/focus-buddy/plugin.json`](../examples/plugins/focus-buddy/plugin.json)。安装：把 `focus-buddy` 整个文件夹复制到 `%LOCALAPPDATA%\Forepaw\plugins\` 后重载。

## plugin.json 字段

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `id` | string | 必须等于文件夹名（缺失时默认文件夹名） |
| `name` | string | 显示名（默认 = id） |
| `version` | string | 版本号（默认 `1.0.0`，仅展示） |
| `description` | string | 一句话说明（仅展示） |
| `enabled` | bool | 是否启用（默认 `true`） |
| `webhook` | string | 可选。只接受 `http://127.0.0.1:<port>/<path>` 或 `http://localhost:<port>/<path>`，端口 1024–65535；其他地址会被忽略并产生告警 |
| `script` | string | 预留字段。v1 不执行脚本；未开启 `allowPluginScripts` 时会产生告警。**即使开启，当前版本也不会运行脚本** |
| `rules` | array | 规则列表，见下 |

### 规则（rule）

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `on` | string | **必填**，要匹配的事件名（见下表，区分大小写，内部按小写归一化） |
| `state` | string | 可选，仅当当前伴侣状态等于该值时才匹配：`idle` `thinking` `working` `done` `error`。空 = 不限制 |
| `say` | string | 让猫猫冒气泡说这句话（建议 ≤ 40 汉字） |
| `saySec` | number | 气泡显示秒数（> 0 才生效，缺省用 2.6 秒） |
| `action` | string | 触发一个动作：`sit` `walk` `run` `swat` `drag` `roll` `sleep` `pet` `meow`。**`pause` / `resume` / `quit` 等控制指令不允许**，会被清除；未知动作会被忽略（不会崩溃） |
| `actionSec` | number | 动作持续秒数（0/缺省 = 默认时长） |
| `sound` | string | `meow` / `purr` / `bell` 之一（仅在设置开启 `sounds` 时发声） |

规则必须至少保留一个效果（`say` / `action` / `sound`），否则整条被丢弃。一条规则可以同时有多个效果。

## 可用事件

| 事件 | 触发时机 |
| --- | --- |
| `click` | 左键短按（未拖动） |
| `swat` | 挥爪动作开始 |
| `drag.start` / `drag.end` | 开始拖动 / 松开（毛线球滚出） |
| `roll` | 晃动鼠标或动作触发的翻滚 |
| `pet` | 摸头（热键 `Ctrl+Alt+F`、单击托盘图标、`action: pet`、MCP `forepaw_action pet`） |
| `meow` | 滚轮或 `action: meow` |
| `sleep` / `wake` | 打盹 / 醒来 |
| `action` | 任意 `TriggerAction` 触发时先发 `action`，紧接着发动作名事件（`sit` `walk` `run` `swat` `drag` `roll` `sleep` `pet` `meow`） |
| `companion.thinking` `companion.working` `companion.done` `companion.error` `companion.idle` | AI 伴侣状态变化（API `POST /v1/companion` 或 MCP `forepaw_companion`） |
| `skin.changed` `skins.reloaded` `plugins.reloaded` `pause` `resume` | 皮肤切换 / 重载 / 暂停恢复（这些事件也会出现在 `/v1/events`，但不带 `on` 之外的数据） |

> 注意 `done` / `error` 是瞬时反馈：`POST /v1/companion {"state":"done"}` 发出 `companion.done` 后，`/v1/status` 的 `companion` 会回到 `idle`。

## 执行模型与限制

- 事件由 UI 线程在每帧 `Tick` 后分发（`App::DispatchEvents`）。通过 API、托盘、热键或鼠标钩子触发的行为事件（如 `pet`、`companion.done`、`meow`）会先进入行为状态机的事件队列，在下一帧（约 16 ms 内）与状态机自身产生的事件（如 `sleep`、`wake`、`drag.end`）一并按发生顺序分发：
  1. 写入 `/v1/events` 日志（最多 80 条）；
  2. 按设置播放内置音效（`meow`→喵、`pet`→呼噜、`click`→铃铛）；
  3. 若 `pluginsEnabled`，调用 `PluginManager::Dispatch(event, companionState)` 收集效果并应用；
  4. 若存在已启用且带回环 webhook 的插件，用后台分离线程 POST 事件。
- **效果预算**：每次 Tick 最多应用 8 条插件效果，防止「插件动作再次触发插件」的无限循环；
- 所有插件效果都不会修改配置、不会退出程序、不会触碰文件系统；
- 单次分发最多返回 16 条效果（按插件名顺序）；
- 插件产生的动作/气泡也会继续触发下一帧的事件（受 8 条预算限制）。

## Webhook

如果某个启用插件的 `webhook` 合法（回环地址），每次事件都会 POST：

```json
{
  "companion": "idle",
  "skin": "qianqian",
  "source": "forepaw",
  "event": "companion.done",
  "plugin": "focus-buddy"
}
```

（`companion` 是分发时行为状态机的伴侣状态名，`skin` 是当前皮肤 id；POST 由 `HttpLocalRequest` 发送，带 `X-Forepaw-Client: 1` 与 `Connection: close`，超时 4 秒，在后台分离线程执行，不阻塞 UI。）

用途举例：本地运行的 Node/Python 小服务启动一个 `http://127.0.0.1:8787/forepaw` 监听端点，收到 `companion.done` 后去发通知、记日志或联动智能家居。**非回环地址一律被拒绝**，避免把桌面事件发到外网。

## 完整示例

```json
{
  "id": "focus-buddy",
  "name": "专注小伙伴",
  "version": "1.0.0",
  "description": "示例插件：摸头时给你打气，AI 进入完成状态时冒爱心并转圈，报错时安慰你。",
  "rules": [
    { "on": "pet", "say": "摸摸头，加油写代码！", "saySec": 2.4, "sound": "purr" },
    { "on": "companion.done", "say": "太棒啦，又搞定一件事！", "saySec": 3.0, "action": "roll", "actionSec": 0.9 },
    { "on": "companion.error", "say": "没关系，深呼吸，我陪你一起看报错～", "saySec": 3.2, "sound": "meow" },
    { "on": "drag.end", "say": "毛线球滚走啦！", "saySec": 1.8 }
  ]
}
```

带状态过滤与 webhook 的例子：

```json
{
  "id": "my-watcher",
  "name": "My Watcher",
  "webhook": "http://127.0.0.1:8787/forepaw",
  "rules": [
    { "on": "companion.working", "state": "working", "say": "还在忙，别急～", "saySec": 2.0 },
    { "on": "click", "say": "在呢在呢！", "saySec": 1.6, "sound": "bell" }
  ]
}
```

## 调试

```powershell
$h = "X-Forepaw-Client: 1"; $b = "http://127.0.0.1:27531"
curl.exe -s -H $h "$b/v1/plugins"            # 查看已加载插件与 warnings
curl.exe -s -H $h -d '{}' "$b/v1/plugins/reload"
curl.exe -s -H $h "$b/v1/events"             # 查看事件流（含 plugin.effect）
curl.exe -s -H $h -d '{"action":"pet"}' "$b/v1/action"
```