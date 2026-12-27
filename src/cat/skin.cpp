#include "cat/skin.h"

#include <cctype>
#include <cstdlib>

#include "core/common.h"
#include "core/json.h"

namespace fp {

namespace {

bool IsHexDigit(char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; }

uint32_t Color(uint32_t rgb) { return 0xFF000000u | (rgb & 0x00FFFFFFu); }

bool ReadColorField(const Json& obj, const char* key, uint32_t& field) {
  if (!obj.Has(key)) return false;
  uint32_t c = 0;
  if (!ParseColorHex(obj.At(key).AsString(), c)) return false;
  field = c;
  return true;
}

bool SimpleFileName(const std::string& name) {
  if (name.empty() || name.size() > 96) return false;
  if (name == "." || name == "..") return false;
  for (char c : name) {
    if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
      return false;
  }
  return true;
}

}  // namespace

bool ParseColorHex(const std::string& text, uint32_t& out) {
  std::string t = Trim(text);
  if (!t.empty() && t[0] == '#') t = t.substr(1);
  if (t.size() == 6) t = "FF" + t;
  if (t.size() != 8) return false;
  for (char c : t) {
    if (!IsHexDigit(c)) return false;
  }
  out = static_cast<uint32_t>(strtoul(t.c_str(), nullptr, 16));
  return true;
}

const char* PatternName(Pattern p) {
  switch (p) {
    case Pattern::Tabby: return "tabby";
    case Pattern::Tuxedo: return "tuxedo";
    case Pattern::Calico: return "calico";
    case Pattern::Point: return "point";
    case Pattern::Bicolor: return "bicolor";
    default: return "solid";
  }
}

const char* AccessoryName(Accessory a) {
  switch (a) {
    case Accessory::None: return "none";
    case Accessory::Bow: return "bow";
    case Accessory::Flower: return "flower";
    default: return "bell";
  }
}

bool ParsePattern(const std::string& text, Pattern& out) {
  std::string t = ToLower(Trim(text));
  if (t == "solid") out = Pattern::Solid;
  else if (t == "tabby") out = Pattern::Tabby;
  else if (t == "tuxedo") out = Pattern::Tuxedo;
  else if (t == "calico") out = Pattern::Calico;
  else if (t == "point" || t == "colorpoint") out = Pattern::Point;
  else if (t == "bicolor") out = Pattern::Bicolor;
  else return false;
  return true;
}

bool ParseAccessory(const std::string& text, Accessory& out) {
  std::string t = ToLower(Trim(text));
  if (t == "none") out = Accessory::None;
  else if (t == "bell") out = Accessory::Bell;
  else if (t == "bow") out = Accessory::Bow;
  else if (t == "flower") out = Accessory::Flower;
  else return false;
  return true;
}

std::vector<Skin> BuiltinSkins() {
  std::vector<Skin> v;

  {  // 前前 · 黑英短 (default)
    Skin s;
    s.id = "qianqian";
    s.name = "前前 · 黑英短";
    s.desc = "圆脸铜瞳的黑色英短，戴一条墨绿项圈和小金铃；Forepaw 的主角。";
    s.fur = Color(0x2B2A33);
    s.furDark = Color(0x191821);
    s.furLight = Color(0x454354);
    s.accent = Color(0x5A586B);
    s.earInner = Color(0xB9707F);
    s.nose = Color(0xC97C8A);
    s.mouth = Color(0x6A3F4C);
    s.eyeOuter = Color(0xD98B1F);
    s.eyeInner = Color(0xFFD465);
    s.collar = Color(0x2E7D6B);
    s.bell = Color(0xF2C14E);
    s.pawPad = Color(0xE58E9C);
    s.blush = Color(0xE88FA3);
    s.pattern = Pattern::Solid;
    s.accessory = Accessory::Bell;
    v.push_back(s);
  }
  {  // 蓝蓝 · 蓝英短
    Skin s;
    s.id = "lanlan";
    s.name = "蓝蓝 · 蓝英短";
    s.desc = "烟灰蓝毛色的温柔英短，铜色圆眼配一条暗红项圈。";
    s.fur = Color(0x5D6579);
    s.furDark = Color(0x434A5D);
    s.furLight = Color(0x7E88A1);
    s.accent = Color(0x909AB4);
    s.earInner = Color(0xC78D9A);
    s.nose = Color(0xC98B96);
    s.mouth = Color(0x4E4150);
    s.eyeOuter = Color(0xD98B1F);
    s.eyeInner = Color(0xFFCC66);
    s.collar = Color(0xB23A48);
    s.bell = Color(0xF2C14E);
    s.pawPad = Color(0xE39AA3);
    s.blush = Color(0xE89AA8);
    s.pattern = Pattern::Solid;
    s.accessory = Accessory::Bell;
    v.push_back(s);
  }
  {  // 小橘 · 橘猫
    Skin s;
    s.id = "juzi";
    s.name = "小橘 · 橘猫";
    s.desc = "带虎斑纹的热心小橘猫，绿眼睛，蓝项圈。";
    s.fur = Color(0xF2A24E);
    s.furDark = Color(0xDD8438);
    s.furLight = Color(0xFFC27D);
    s.accent = Color(0xC4681F);
    s.earInner = Color(0xF3A6A0);
    s.nose = Color(0xE3857E);
    s.mouth = Color(0x7A4A38);
    s.eyeOuter = Color(0x5E9E3E);
    s.eyeInner = Color(0xB9E36E);
    s.collar = Color(0x3A6FB0);
    s.bell = Color(0xF2C14E);
    s.pawPad = Color(0xF2A2A6);
    s.blush = Color(0xF58E8E);
    s.pattern = Pattern::Tabby;
    s.accessory = Accessory::Bell;
    v.push_back(s);
  }
  {  // 奶牛 · 奶牛猫
    Skin s;
    s.id = "naigai";
    s.name = "奶牛 · 奶牛猫";
    s.desc = "白肚皮白手套的奶牛猫，琥珀色眼睛，姜黄项圈。";
    s.fur = Color(0x2A2A30);
    s.furDark = Color(0x18181F);
    s.furLight = Color(0x414150);
    s.accent = Color(0xF7F4EE);
    s.earInner = Color(0xD690A0);
    s.nose = Color(0xE28A94);
    s.mouth = Color(0x6A3F4C);
    s.eyeOuter = Color(0xC98A2B);
    s.eyeInner = Color(0xFFD465);
    s.collar = Color(0xE0A93B);
    s.bell = Color(0xF2C14E);
    s.pawPad = Color(0xE58E9C);
    s.blush = Color(0xE88FA3);
    s.pattern = Pattern::Tuxedo;
    s.accessory = Accessory::Bell;
    v.push_back(s);
  }
  {  // 三花 · 三花猫
    Skin s;
    s.id = "sanhua";
    s.name = "三花 · 三花猫";
    s.desc = "白底黑橘三色花猫，绿眼睛，粉项圈。";
    s.fur = Color(0xF8F4ED);
    s.furDark = Color(0xE5DDD0);
    s.furLight = Color(0xFFFFFF);
    s.accent = Color(0x2B2A33);
    s.accent2 = Color(0xF09A4A);
    s.earInner = Color(0xF0A5AE);
    s.nose = Color(0xE0898F);
    s.mouth = Color(0x8A5560);
    s.eyeOuter = Color(0x5E9E3E);
    s.eyeInner = Color(0xB9E36E);
    s.collar = Color(0xE3668C);
    s.bell = Color(0xF2C14E);
    s.pawPad = Color(0xF0A5AE);
    s.blush = Color(0xF7A6B4);
    s.pattern = Pattern::Calico;
    s.accessory = Accessory::Bell;
    v.push_back(s);
  }
  {  // 暹罗 · 暹罗猫
    Skin s;
    s.id = "xianluo";
    s.name = "暹罗 · 暹罗猫";
    s.desc = "奶油色身体、深色重点色的蓝眼暹罗，系一只小蝴蝶结。";
    s.fur = Color(0xEDE0C8);
    s.furDark = Color(0xD8C6A4);
    s.furLight = Color(0xFBF3E3);
    s.accent = Color(0x4B3A32);
    s.earInner = Color(0x8B6A67);
    s.nose = Color(0x5E4A44);
    s.mouth = Color(0x5E4A44);
    s.eyeOuter = Color(0x3F7FD0);
    s.eyeInner = Color(0x9FD0FF);
    s.collar = Color(0xC94F6D);
    s.bell = Color(0xF2C14E);
    s.pawPad = Color(0xB98A8A);
    s.blush = Color(0xEBA8A8);
    s.pattern = Pattern::Point;
    s.accessory = Accessory::Bow;
    v.push_back(s);
  }
  return v;
}

const Skin* FindBuiltin(const std::string& id) {
  static const std::vector<Skin> builtins = BuiltinSkins();
  for (const auto& s : builtins) {
    if (s.id == id) return &s;
  }
  return nullptr;
}

bool LoadCustomSkin(const std::string& dir, Skin& out, std::string& err) {
  std::string text;
  if (!ReadTextFile(JoinPath(dir, "skin.json"), text)) {
    err = "missing skin.json";
    return false;
  }
  Json j;
  std::string perr;
  if (!Json::Parse(text, j, &perr)) {
    err = "invalid json: " + perr;
    return false;
  }
  if (!j.IsObject()) {
    err = "skin.json must be an object";
    return false;
  }
  std::string id = j.At("id").AsString();
  if (!IsSafeId(id)) {
    err = "invalid or missing id (allowed: letters, digits, '_' and '-')";
    return false;
  }
  std::string baseId = j.At("base").AsString("qianqian");
  const Skin* base = FindBuiltin(baseId);
  Skin s = base ? *base : BuiltinSkins().front();
  s.id = id;
  s.builtin = false;
  s.dir = dir;
  std::string name = j.At("name").AsString(id);
  if (name.size() > 80) name = name.substr(0, 80);
  s.name = name;
  s.desc = j.At("desc").AsString("");
  if (s.desc.size() > 200) s.desc = s.desc.substr(0, 200);

  if (j.At("colors").IsObject()) {
    const Json& c = j.At("colors");
    ReadColorField(c, "fur", s.fur);
    ReadColorField(c, "furDark", s.furDark);
    ReadColorField(c, "furLight", s.furLight);
    ReadColorField(c, "accent", s.accent);
    ReadColorField(c, "accent2", s.accent2);
    ReadColorField(c, "earInner", s.earInner);
    ReadColorField(c, "nose", s.nose);
    ReadColorField(c, "mouth", s.mouth);
    ReadColorField(c, "eyeOuter", s.eyeOuter);
    ReadColorField(c, "eyeInner", s.eyeInner);
    ReadColorField(c, "collar", s.collar);
    ReadColorField(c, "bell", s.bell);
    ReadColorField(c, "pawPad", s.pawPad);
    ReadColorField(c, "blush", s.blush);
  }
  if (j.Has("pattern")) {
    Pattern p;
    if (!ParsePattern(j.At("pattern").AsString(), p)) {
      err = "unknown pattern (use solid/tabby/tuxedo/calico/point/bicolor)";
      return false;
    }
    s.pattern = p;
  }
  if (j.Has("accessory")) {
    Accessory a;
    if (!ParseAccessory(j.At("accessory").AsString(), a)) {
      err = "unknown accessory (use none/bell/bow/flower)";
      return false;
    }
    s.accessory = a;
  }
  if (j.At("sounds").IsObject()) {
    const Json& snd = j.At("sounds");
    auto pick = [&](const char* key, std::string& field) -> bool {
      if (!snd.Has(key)) return true;
      std::string fn = snd.At(key).AsString();
      if (fn.empty()) {
        field.clear();
        return true;
      }
      if (!SimpleFileName(fn)) {
        err = std::string("invalid sound file name for ") + key;
        return false;
      }
      if (!FileExists(JoinPath(dir, fn))) {
        err = std::string("sound file not found: ") + fn;
        return false;
      }
      field = fn;
      return true;
    };
    if (!pick("meow", s.soundMeow) || !pick("purr", s.soundPurr) || !pick("bell", s.soundBell)) return false;
  }
  out = s;
  return true;
}

std::string SkinTemplateJson() {
  const Skin& s = *FindBuiltin("qianqian");
  auto hex = [](uint32_t c) { return Format("#%06X", c & 0xFFFFFFu); };
  Json j = Json::MakeObject();
  j.Set("_help", "复制本目录并改名即可制作自定义皮肤；id 必须与文件夹名一致（字母/数字/_/-）。colors 可只写想覆盖的项。");
  j.Set("id", "my-skin");
  j.Set("name", "我的小猫");
  j.Set("desc", "用 base 继承一只内置小猫，再覆盖颜色与花纹。");
  j.Set("base", "qianqian");
  Json c = Json::MakeObject();
  c.Set("fur", hex(s.fur));
  c.Set("furDark", hex(s.furDark));
  c.Set("furLight", hex(s.furLight));
  c.Set("accent", hex(s.accent));
  c.Set("accent2", hex(s.accent2));
  c.Set("earInner", hex(s.earInner));
  c.Set("nose", hex(s.nose));
  c.Set("mouth", hex(s.mouth));
  c.Set("eyeOuter", hex(s.eyeOuter));
  c.Set("eyeInner", hex(s.eyeInner));
  c.Set("collar", hex(s.collar));
  c.Set("bell", hex(s.bell));
  c.Set("pawPad", hex(s.pawPad));
  c.Set("blush", hex(s.blush));
  j.Set("colors", c);
  j.Set("pattern", "solid");
  j.Set("accessory", "bell");
  Json snd = Json::MakeObject();
  snd.Set("_help", "可选：把 meow.wav / purr.wav / bell.wav 放进皮肤目录后，在下面填文件名即可替换内置合成音效。");
  j.Set("sounds", snd);
  return j.DumpPretty(2) + "\n";
}

bool WriteSkinTemplate(const std::string& skinsDir) {
  std::string tplDir = JoinPath(skinsDir, "_template");
  EnsureDir(tplDir);
  return WriteTextFile(JoinPath(tplDir, "skin.json"), SkinTemplateJson());
}

void SkinRegistry::Init(const std::string& skinsDir) { Reload(skinsDir); }

bool SkinRegistry::Reload(const std::string& skinsDir) {
  std::vector<Skin> next = BuiltinSkins();
  EnsureDir(skinsDir);
  for (const auto& name : ListDirs(skinsDir)) {
    if (name == "_template") continue;
    Skin s;
    std::string err;
    if (LoadCustomSkin(JoinPath(skinsDir, name), s, err) && s.id == name) {  // id must equal the folder name
      bool dup = false;
      for (const auto& e : next) {
        if (e.id == s.id) {
          dup = true;
          break;
        }
      }
      if (!dup) next.push_back(s);
    }
  }
  skins_ = std::move(next);
  return true;
}

const Skin* SkinRegistry::Find(const std::string& id) const {
  for (const auto& s : skins_) {
    if (s.id == id) return &s;
  }
  return nullptr;
}

}  // namespace fp