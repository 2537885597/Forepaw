# 皮肤（Skins）

Forepaw 的猫猫造型完全由皮肤数据驱动：颜色、花纹、配饰、项圈铃铛、可选音效。内置 6 款皮肤写在 `src/cat/skin.cpp`，自定义皮肤是数据目录 `skins/<id>/skin.json` 里的一个 JSON 文件。

## 内置皮肤

| id | 名字 | 花纹 | 配饰 | 特点 |
| --- | --- | --- | --- | --- |
| `qianqian` | 前前 · 黑英短 | `solid` 纯色 | `bell` | 默认。圆脸铜瞳的黑色英短，墨绿项圈 + 金铃铛 |
| `lanlan` | 蓝蓝 · 蓝英短 | `solid` | `bell` | 烟灰蓝毛色的温柔英短，铜色圆眼，暗红项圈 |
| `juzi` | 小橘 · 橘猫 | `tabby` 虎斑 | `bell` | 带虎斑纹的热心小橘猫，绿眼睛，蓝项圈 |
| `naigai` | 奶牛 · 奶牛猫 | `tuxedo` 燕尾服 | `bell` | 白肚皮白手套的奶牛猫，琥珀色眼睛，姜黄项圈 |
| `sanhua` | 三花 · 三花猫 | `calico` 三花 | `bell` | 白底黑橘三色花猫，绿眼睛，粉项圈 |
| `xianluo` | 暹罗 · 暹罗猫 | `point` 重点色 | `bow` 蝴蝶结 | 奶油色身体 + 深色重点色，蓝眼睛，系小蝴蝶结 |

预览见仓库 [`assets/preview.png`](../assets/preview.png)（下方 6 张皮肤卡）。

## 自定义皮肤

1. 启动一次 Forepaw，数据目录会自动生成 `skins\_template\skin.json` 模板；
2. 把模板目录复制一份，文件夹改名为你的皮肤 id（例如 `skins\mint\`），并把 `skin.json` 里的 `"id"` 改成**完全相同的 id**；
3. 修改颜色 / 花纹 / 配饰，保存；
4. 托盘菜单 → 皮肤 →「重新加载皮肤」，或 `POST /v1/skins/reload`，或 `POST /v1/skins/select {"id":"mint"}`。

示例：[`examples/skins/mint/skin.json`](../examples/skins/mint/skin.json)（薄荷绿曼基康 + 小雏菊 + 蓝眼睛）。

### 字段说明

| 字段 | 必填 | 说明 |
| --- | --- | --- |
| `id` | 是 | 字母、数字、`_`、`-`，长度 1–48，首字符不能是 `.` 或 `-`；**必须与文件夹名一致**，重复则忽略 |
| `name` | 否 | 显示名（默认 = id，最多 80 字节） |
| `desc` | 否 | 一句话描述（最多 200 字节） |
| `base` | 否 | 继承的内置皮肤 id：`qianqian` / `lanlan` / `juzi` / `naigai` / `sanhua` / `xianluo`。未知或省略时回退 `qianqian`。未覆盖的字段全部继承 |
| `colors` | 否 | 颜色覆盖表，键见下，值为 `#RRGGBB` 或 `#AARRGGBB`。格式错误的项会被忽略（保持继承值） |
| `pattern` | 否 | 花纹：`solid`（纯色）、`tabby`（虎斑）、`tuxedo`（燕尾服/奶牛）、`calico`（三花）、`point`（重点色）、`bicolor`（双色）。未知值 → 皮肤加载失败 |
| `accessory` | 否 | 配饰：`none`、`bell`（项圈铃铛）、`bow`（蝴蝶结）、`flower`（小花）。未知值 → 加载失败 |
| `sounds` | 否 | `{"meow":"meow.wav","purr":"purr.wav","bell":"bell.wav"}`：皮肤目录内的自定义音效文件名（只能是纯文件名，不能含路径分隔符或 `..`；文件必须存在，否则加载失败）。空字符串表示使用默认合成音 |

`colors` 支持的键（括号内为默认 `qianqian` 的值）：

| 键 | 作用 | 默认 |
| --- | --- | --- |
| `fur` | 主毛色 | `#2B2A33` |
| `furDark` | 深色毛/描边/耳朵背面 | `#1A1922` |
| `furLight` | 亮部/高光 | `#43414F` |
| `accent` | 花纹主色（白斑 / 虎斑条纹 / 重点色） | `#565365` |
| `accent2` | 第二斑块色（三花的橘斑） | `#F09A4A` |
| `earInner` | 耳内粉色 | `#B9707F` |
| `nose` | 鼻子 | `#C97C8A` |
| `mouth` | 嘴/胡须根部 | `#5D3945` |
| `eyeOuter` | 虹膜外圈 | `#D98B1F` |
| `eyeInner` | 虹膜内圈/高光 | `#FFD465` |
| `collar` | 项圈 | `#2E7D6B` |
| `bell` | 铃铛 | `#F2C14E` |
| `pawPad` | 肉垫 | `#E58E9C` |
| `blush` | 腮红 | `#E88FA3` |

### 完整示例

```json
{
  "id": "mint",
  "name": "薄荷 · 薄荷曼基康",
  "desc": "把前前的黑毛换成薄荷绿，配一朵小雏菊和蓝眼睛",
  "base": "qianqian",
  "colors": {
    "fur": "#7FBFA4",
    "furDark": "#4F9478",
    "furLight": "#E6F5EC",
    "accent": "#F7F3E8",
    "earInner": "#F4B8C4",
    "eyeOuter": "#2C4A63",
    "eyeInner": "#7FD6E8",
    "collar": "#F0A35E",
    "bell": "#FFD86B"
  },
  "pattern": "bicolor",
  "accessory": "flower"
}
```

### 自定义音效

把 `meow.wav`（喵）、`purr.wav`（呼噜）、`bell.wav`（铃铛）放进皮肤目录，然后在 `skin.json` 中声明：

```json
"sounds": { "meow": "my-meow.wav", "bell": "my-bell.wav" }
```

要求：标准 PCM WAV 文件（`PlaySoundW` 支持的类型，建议 22050 Hz / 16-bit / 单声道，时长 < 1 秒）。只有在设置里打开 `sounds` 后才会播放。

## 加载与校验规则

- 扫描 `skins/` 下的一级子目录（跳过 `_template` 与非法目录名）；
- `skin.json` 缺失、不是合法 JSON、`id` 非法或与文件夹名不一致、`pattern`/`accessory` 未知、引用的音效文件不存在 → 该皮肤被**跳过**（不影响其他皮肤与程序运行）；
- 与内置皮肤或其他自定义皮肤 id 重复 → 跳过；
- 皮肤注册表最多按目录名字母序加载；`/v1/skins` 与托盘菜单按「内置 6 款 + 自定义」顺序显示；
- 当前选中的自定义皮肤被删除后，重载会自动回退到 `qianqian` 并写回 `config.json`；
- 皮肤目录只读，Forepaw 不会修改你的 `skin.json`（`_template` 除外，每次重载会重写模板）。

## 用 API 管理

```powershell
$h = "X-Forepaw-Client: 1"; $b = "http://127.0.0.1:27531"
curl.exe -s -H $h "$b/v1/skins"
curl.exe -s -H $h -d '{"id":"mint"}' "$b/v1/skins/select"
curl.exe -s -H $h -d '{}' "$b/v1/skins/reload"
```