// Forepaw unit tests (no GUI): core helpers, JSON, config, zip safety, skins, behavior, plugins, MCP.
// Build: see build.ps1 -Test  (g++ tests/test_core.cpp ... -o dist/test_core.exe)

#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

#include "cat/behavior.h"
#include "cat/skin.h"
#include "core/common.h"
#include "core/config.h"
#include "core/json.h"
#include "core/zip.h"
#include "ext/mcp.h"
#include "ext/plugins.h"

using namespace fp;

static int g_failed = 0;
static int g_passed = 0;

#define CHECK(cond)                                                               \
  do {                                                                            \
    if (cond) {                                                                   \
      ++g_passed;                                                                 \
    } else {                                                                      \
      ++g_failed;                                                                 \
      std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);               \
    }                                                                             \
  } while (0)

#define CHECK_EQ(a, b)                                                            \
  do {                                                                            \
    auto _va = (a);                                                               \
    auto _vb = (b);                                                               \
    if (_va == _vb) {                                                             \
      ++g_passed;                                                                 \
    } else {                                                                      \
      ++g_failed;                                                                 \
      std::printf("  FAIL %s:%d  %s == %s\n", __FILE__, __LINE__, #a, #b);        \
    }                                                                             \
  } while (0)

static std::string TempDir() {
  wchar_t buf[MAX_PATH];
  GetTempPathW(MAX_PATH, buf);
  std::string dir = JoinPath(Narrow(buf), Format("forepaw_tests_%lu", static_cast<unsigned long>(GetCurrentProcessId())));
  RemoveTree(dir);
  EnsureDir(dir);
  return dir;
}

static void TestStrings() {
  std::printf("[strings & paths]\n");
  CHECK_EQ(Trim("  hi \t\n"), std::string("hi"));
  CHECK_EQ(ToLower("FoRePaW"), std::string("forepaw"));
  auto parts = Split("a,b,,c", ',');
  CHECK_EQ(parts.size(), static_cast<size_t>(4));
  CHECK_EQ(Join({"x", "y", "z"}, "-"), std::string("x-y-z"));
  CHECK_EQ(ReplaceAll("a-b-b", "b", "c"), std::string("a-c-c"));
  CHECK(StartsWith("Forepaw.exe", "Forepaw"));
  CHECK(EndsWith("skin.json", ".json"));
  CHECK(IsSafeId("qianqian"));
  CHECK(IsSafeId("mint-2_x"));
  CHECK(!IsSafeId(""));
  CHECK(!IsSafeId("../evil"));
  CHECK(!IsSafeId("a b"));
  CHECK(!IsSafeId("a/b"));
  CHECK(IsPathInside("C:\\data\\skins", "C:\\data\\skins\\a\\b"));
  CHECK(!IsPathInside("C:\\data\\skins", "C:\\data\\skins\\..\\x"));
  CHECK(!IsPathInside("C:\\data\\skins", "C:\\data\\skins2\\a"));
  CHECK_EQ(Widen("前前"), std::wstring(L"前前"));
  CHECK_EQ(Narrow(L"Forepaw 前前"), std::string("Forepaw 前前"));
}

static void TestJson() {
  std::printf("[json]\n");
  Json j;
  std::string err;
  CHECK(Json::Parse("{\"a\":1,\"b\":[true,null,\"x\\\"y\"],\"c\":{\"d\":-2.5}}", j, &err));
  CHECK(j.IsObject());
  CHECK(j.Has("a"));
  CHECK_EQ(j.At("a").AsInt(), 1);
  CHECK_EQ(j.At("b").Size(), static_cast<size_t>(3));
  CHECK_EQ(j.At("b").At(0).AsBool(), true);
  CHECK(j.At("b").At(1).IsNull());
  CHECK_EQ(j.At("b").At(2).AsString(), std::string("x\"y"));
  CHECK_EQ(j.At("c").At("d").AsDouble(), -2.5);
  CHECK_EQ(j.At("missing").AsString("fallback"), std::string("fallback"));

  Json bad;
  CHECK(!Json::Parse("{oops", bad, &err));
  CHECK(!err.empty());

  Json out = Json::MakeObject();
  out.Set("name", "前前");
  out.Set("n", 42);
  out.Set("ok", true);
  out.Set("pi", 3.25);
  Json arr = Json::MakeArray();
  arr.Push("a");
  arr.Push(2);
  out.Set("arr", arr);
  std::string dumped = out.Dump();
  Json back;
  CHECK(Json::Parse(dumped, back, &err));
  CHECK_EQ(back.At("name").AsString(), std::string("前前"));
  CHECK_EQ(back.At("n").AsInt(), 42);
  CHECK(back.At("ok").AsBool());
  CHECK_EQ(back.At("pi").AsDouble(), 3.25);
  CHECK_EQ(back.At("arr").Size(), static_cast<size_t>(2));

  // Dump of strings must escape quotes and backslashes.
  Json esc = Json::MakeObject();
  esc.Set("s", "a\"b\\c");
  Json escBack;
  CHECK(Json::Parse(esc.Dump(), escBack, &err));
  CHECK_EQ(escBack.At("s").AsString(), std::string("a\"b\\c"));
}

static void TestConfig() {
  std::printf("[config]\n");
  Config def;
  CHECK_EQ(def.skin, std::string("qianqian"));
  CHECK_EQ(def.size, std::string("m"));
  CHECK(def.replaceCursor);
  CHECK(!def.sounds);
  CHECK_EQ(NormalizeSize("S"), std::string("s"));
  CHECK_EQ(NormalizeSize("XL"), std::string("xl"));
  CHECK_EQ(NormalizeSize("weird"), std::string("m"));
  CHECK_EQ(ScaleForSize("s"), 0.8);
  CHECK_EQ(ScaleForSize("xl"), 1.5);

  Json partial;
  std::string err;
  CHECK(Json::Parse("{\"size\":\"l\",\"sounds\":true,\"sleepAfterSec\":5,\"skin\":\"lanlan\"}", partial, &err));
  Config c = Config::FromJson(partial);
  CHECK_EQ(c.size, std::string("l"));
  CHECK(c.sounds);
  CHECK_EQ(c.sleepAfterSec, 5);
  CHECK_EQ(c.skin, std::string("lanlan"));
  CHECK(c.replaceCursor);  // untouched defaults survive

  const std::string dir = TempDir();
  const std::string path = JoinPath(dir, "config.json");
  CHECK(SaveConfig(path, c));
  Config loaded = LoadConfig(path);
  CHECK_EQ(loaded.size, std::string("l"));
  CHECK(loaded.sounds);
  CHECK_EQ(loaded.sleepAfterSec, 5);
  CHECK_EQ(loaded.skin, std::string("lanlan"));
  Config missing = LoadConfig(JoinPath(dir, "nope.json"));
  CHECK_EQ(missing.skin, std::string("qianqian"));
  RemoveTree(dir);
}

// --- tiny stored-zip writer used to exercise ZipExtract -----------------------
static void Z16(std::string& s, uint16_t v) {
  s.push_back(static_cast<char>(v & 0xFF));
  s.push_back(static_cast<char>((v >> 8) & 0xFF));
}
static void Z32(std::string& s, uint32_t v) {
  s.push_back(static_cast<char>(v & 0xFF));
  s.push_back(static_cast<char>((v >> 8) & 0xFF));
  s.push_back(static_cast<char>((v >> 16) & 0xFF));
  s.push_back(static_cast<char>((v >> 24) & 0xFF));
}
static std::string MakeStoredZip(const std::vector<std::pair<std::string, std::string>>& entries) {
  std::string zip, cd;
  for (const auto& e : entries) {
    const uint32_t off = static_cast<uint32_t>(zip.size());
    Z32(zip, 0x04034b50u); Z16(zip, 20); Z16(zip, 0); Z16(zip, 0); Z16(zip, 0); Z16(zip, 0);
    Z32(zip, 0); Z32(zip, static_cast<uint32_t>(e.second.size())); Z32(zip, static_cast<uint32_t>(e.second.size()));
    Z16(zip, static_cast<uint16_t>(e.first.size())); Z16(zip, 0);
    zip += e.first; zip += e.second;
    Z32(cd, 0x02014b50u); Z16(cd, 20); Z16(cd, 20); Z16(cd, 0); Z16(cd, 0); Z16(cd, 0); Z16(cd, 0);
    Z32(cd, 0); Z32(cd, static_cast<uint32_t>(e.second.size())); Z32(cd, static_cast<uint32_t>(e.second.size()));
    Z16(cd, static_cast<uint16_t>(e.first.size())); Z16(cd, 0); Z16(cd, 0); Z16(cd, 0); Z16(cd, 0); Z32(cd, 0); Z32(cd, off);
    cd += e.first;
  }
  const uint32_t cdOff = static_cast<uint32_t>(zip.size());
  zip += cd;
  Z32(zip, 0x06054b50u); Z16(zip, 0); Z16(zip, 0);
  Z16(zip, static_cast<uint16_t>(entries.size())); Z16(zip, static_cast<uint16_t>(entries.size()));
  Z32(zip, static_cast<uint32_t>(cd.size())); Z32(zip, cdOff); Z16(zip, 0);
  return zip;
}

static void TestZip() {
  std::printf("[zip]\n");
  const std::string dir = TempDir();
  std::string err;
  const std::string zip = MakeStoredZip({{"a.txt", "hello forepaw"}, {"sub/b.txt", "second"}});
  CHECK(ZipExtract(zip, dir, err));
  std::string s;
  CHECK(ReadTextFile(JoinPath(dir, "a.txt"), s));
  CHECK_EQ(s, std::string("hello forepaw"));
  CHECK(ReadTextFile(JoinPath(dir, "sub") + "\\b.txt", s));
  CHECK_EQ(s, std::string("second"));

  // Path traversal must be rejected (whole archive fails, nothing escapes).
  const std::string evil = MakeStoredZip({{"../escape.txt", "bad"}});
  std::string err2;
  CHECK(!ZipExtract(evil, dir, err2));
  CHECK(err2.find("unsafe") != std::string::npos);
  CHECK(!FileExists(JoinPath(ParentDir(dir), "escape.txt")));

  // Absolute / drive paths are rejected too.
  const std::string evil2 = MakeStoredZip({{"C:/temp/abs.txt", "bad"}});
  std::string err3;
  CHECK(!ZipExtract(evil2, dir, err3));
  CHECK(!FileExists("C:\\temp\\abs.txt"));

  // Garbage input fails cleanly.
  std::string err4;
  CHECK(!ZipExtract("not a zip at all", dir, err4));
  RemoveTree(dir);
}

static void TestSkins() {
  std::printf("[skins]\n");
  CHECK_EQ(BuiltinSkins().size(), static_cast<size_t>(6));
  CHECK(FindBuiltin("qianqian") != nullptr);
  CHECK(FindBuiltin("lanlan") != nullptr);
  CHECK(FindBuiltin("nope") == nullptr);

  uint32_t col = 0;
  CHECK(ParseColorHex("#FF8800", col));
  CHECK_EQ(col, 0xFFFF8800u);
  CHECK(ParseColorHex("#11223344", col));
  CHECK_EQ(col, 0x11223344u);
  CHECK(!ParseColorHex("orange", col));
  CHECK(!ParseColorHex("#12", col));

  Pattern pat = Pattern::Solid;
  CHECK(ParsePattern("tabby", pat) && pat == Pattern::Tabby);
  CHECK(!ParsePattern("stripey", pat));
  Accessory acc = Accessory::None;
  CHECK(ParseAccessory("flower", acc) && acc == Accessory::Flower);

  const std::string dir = TempDir();
  CHECK(WriteSkinTemplate(dir));
  CHECK(FileExists(JoinPath(dir, "_template\\skin.json")));

  // Valid custom skin inheriting from qianqian.
  const std::string mint = JoinPath(dir, "mint");
  EnsureDir(mint);
  CHECK(WriteTextFile(JoinPath(mint, "skin.json"),
                      "{\"id\":\"mint\",\"name\":\"Mint\",\"base\":\"qianqian\",\"colors\":{\"fur\":\"#7FBFA4\"},"
                      "\"pattern\":\"bicolor\",\"accessory\":\"flower\"}"));
  // Broken skin (unknown pattern) must be skipped, not crash.
  const std::string broken = JoinPath(dir, "broken");
  EnsureDir(broken);
  CHECK(WriteTextFile(JoinPath(broken, "skin.json"), "{\"id\":\"broken\",\"pattern\":\"stripey\"}"));
  // Skin whose declared id disagrees with its folder name must be rejected.
  const std::string liar = JoinPath(dir, "liar");
  EnsureDir(liar);
  CHECK(WriteTextFile(JoinPath(liar, "skin.json"), "{\"id\":\"other\",\"name\":\"Liar\"}"));

  SkinRegistry reg;
  reg.Init(dir);
  CHECK_EQ(reg.All().size(), static_cast<size_t>(7));
  const Skin* m = reg.Find("mint");
  CHECK(m != nullptr);
  if (m) {
    CHECK_EQ(m->fur, 0xFF7FBFA4u);
    CHECK(m->pattern == Pattern::Bicolor);
    CHECK(m->accessory == Accessory::Flower);
    CHECK_EQ(m->collar, FindBuiltin("qianqian")->collar);  // inherited
    CHECK(!m->builtin);
  }
  CHECK(reg.Find("liar") == nullptr);
  RemoveTree(dir);
}

static void TestPlugins() {
  std::printf("[plugins]\n");
  const std::string dir = TempDir();
  // Valid plugin.
  const std::string p1 = JoinPath(dir, "focus-buddy");
  EnsureDir(p1);
  CHECK(WriteTextFile(JoinPath(p1, "plugin.json"),
                      "{\"id\":\"focus-buddy\",\"name\":\"Focus Buddy\",\"version\":\"1.0.0\","
                      "\"webhook\":\"http://127.0.0.1:18787/hook\","
                      "\"rules\":[{\"on\":\"pet\",\"say\":\"加油\",\"saySec\":2.0,\"sound\":\"purr\"},"
                      "{\"on\":\"click\",\"action\":\"roll\",\"actionSec\":0.5},"
                      "{\"on\":\"click\",\"action\":\"pause\"}]}"));
  // Plugin with non-loopback webhook: loads, but webhook ignored + warning.
  const std::string p2 = JoinPath(dir, "remote-hook");
  EnsureDir(p2);
  CHECK(WriteTextFile(JoinPath(p2, "plugin.json"),
                      "{\"id\":\"remote-hook\",\"webhook\":\"http://example.com/hook\",\"rules\":[{\"on\":\"meow\",\"say\":\"mew\"}]}"));
  // Invalid: folder/id mismatch.
  const std::string p3 = JoinPath(dir, "bad-id");
  EnsureDir(p3);
  CHECK(WriteTextFile(JoinPath(p3, "plugin.json"), "{\"id\":\"other\",\"rules\":[]}"));

  PluginManager pm;
  pm.Load(dir, false);
  CHECK_EQ(pm.Count(), static_cast<size_t>(2));
  CHECK_EQ(pm.EnabledCount(), static_cast<size_t>(2));
  CHECK(pm.HasWebhooks());
  CHECK(!pm.warnings().empty());
  const PluginInfo* buddy = nullptr;
  for (const auto& p : pm.plugins()) {
    if (p.id == "focus-buddy") buddy = &p;
  }
  CHECK(buddy != nullptr);
  if (buddy) {
    // The third rule only had action "pause", which is not allowed for plugins, so the
    // whole rule is dropped (2 left).
    CHECK_EQ(buddy->rules.size(), static_cast<size_t>(2));
    CHECK_EQ(buddy->webhook, std::string("http://127.0.0.1:18787/hook"));
  }

  auto effects = pm.Dispatch("pet", "idle");
  CHECK_EQ(effects.size(), static_cast<size_t>(1));
  if (!effects.empty()) {
    CHECK_EQ(effects[0].say, std::string("加油"));
    CHECK_EQ(effects[0].sound, std::string("purr"));
    CHECK_EQ(effects[0].pluginId, std::string("focus-buddy"));
  }
  auto clickFx = pm.Dispatch("click", "idle");
  // Only the roll rule survives; the pause rule was neutralised.
  size_t withAction = 0;
  for (const auto& e : clickFx) {
    if (!e.action.empty()) ++withAction;
  }
  CHECK_EQ(withAction, static_cast<size_t>(1));
  CHECK(pm.Dispatch("unknown.event", "idle").empty());

  Json j = pm.ToJson();
  CHECK(j.Has("ok"));
  CHECK_EQ(j.At("plugins").Size(), static_cast<size_t>(2));
  CHECK(j.At("plugins").IsArray());
  CHECK(j.At("warnings").Size() >= 1);

  // Disabled plugins don't dispatch.
  const std::string disabledDir = JoinPath(dir, "off");
  EnsureDir(disabledDir);
  CHECK(WriteTextFile(JoinPath(disabledDir, "plugin.json"), "{\"id\":\"off\",\"enabled\":false,\"rules\":[{\"on\":\"click\",\"say\":\"x\"}]}"));
  pm.Load(dir, false);
  CHECK_EQ(pm.Count(), static_cast<size_t>(3));
  CHECK_EQ(pm.EnabledCount(), static_cast<size_t>(2));
  RemoveTree(dir);
}

static void TestMcp() {
  std::printf("[mcp]\n");
  int calls = 0;
  std::string lastOp;
  OpExecutor exec = [&](const std::string& op, const Json& args, Json& result, std::string& err) -> bool {
    ++calls;
    lastOp = op;
    if (op == "status") {
      result = Json::MakeObject();
      result.Set("ok", true);
      result.Set("name", "Forepaw");
      return true;
    }
    if (op == "say") {
      if (args.At("text").AsString().empty()) {
        err = "missing field: text";
        return false;
      }
      result = Json::MakeObject();
      result.Set("ok", true);
      result.Set("text", args.At("text").AsString());
      return true;
    }
    err = "unknown operation: " + op;
    return false;
  };

  std::string err;
  Json j;
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-03-26\"}}", j, &err));
  Json r = McpHandle(j, exec);
  CHECK_EQ(r.At("jsonrpc").AsString(), std::string("2.0"));
  CHECK_EQ(r.At("id").AsInt(), 1);
  CHECK_EQ(r.At("result").At("protocolVersion").AsString(), std::string("2025-03-26"));
  CHECK(r.At("result").At("capabilities").Has("tools"));
  CHECK_EQ(r.At("result").At("serverInfo").At("name").AsString(), std::string("forepaw"));

  // Notification: no id -> null response.
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}", j, &err));
  CHECK(McpHandle(j, exec).IsNull());

  // tools/list -> 8 tools.
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}", j, &err));
  r = McpHandle(j, exec);
  CHECK_EQ(r.At("result").At("tools").Size(), static_cast<size_t>(8));

  // tools/call forepaw_status -> ok.
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"forepaw_status\",\"arguments\":{}}}", j, &err));
  r = McpHandle(j, exec);
  CHECK_EQ(r.At("id").AsInt(), 3);
  CHECK_EQ(lastOp, std::string("status"));
  CHECK(!r.At("result").At("isError").AsBool(true));
  CHECK(r.At("result").At("structuredContent").At("ok").AsBool());

  // tools/call forepaw_say maps text -> say op.
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"forepaw_say\",\"arguments\":{\"text\":\"hello\"}}}", j, &err));
  r = McpHandle(j, exec);
  CHECK_EQ(lastOp, std::string("say"));
  CHECK(!r.At("result").At("isError").AsBool(true));
  CHECK_EQ(r.At("result").At("structuredContent").At("text").AsString(), std::string("hello"));

  // tools/call forepaw_say without text -> executor error -> isError true.
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"tools/call\",\"params\":{\"name\":\"forepaw_say\",\"arguments\":{}}}", j, &err));
  r = McpHandle(j, exec);
  CHECK(r.At("result").At("isError").AsBool());

  // Unknown tool -> JSON-RPC error -32602.
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"tools/call\",\"params\":{\"name\":\"nope\",\"arguments\":{}}}", j, &err));
  r = McpHandle(j, exec);
  CHECK_EQ(r.At("error").At("code").AsInt(), -32602);

  // Unknown method -> -32601.
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"does/not/exist\"}", j, &err));
  r = McpHandle(j, exec);
  CHECK_EQ(r.At("error").At("code").AsInt(), -32601);

  // Malformed request object with an id -> -32600; without an id it is ignored (notification).
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":9}", j, &err));
  r = McpHandle(j, exec);
  CHECK_EQ(r.At("error").At("code").AsInt(), -32600);
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\"}", j, &err));
  CHECK(McpHandle(j, exec).IsNull());

  // ping
  CHECK(Json::Parse("{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"ping\"}", j, &err));
  r = McpHandle(j, exec);
  CHECK(r.At("result").IsObject());

  // Error helper shape.
  Json e = McpError(Json(), -32700, "Parse error");
  CHECK_EQ(e.At("error").At("code").AsInt(), -32700);
  CHECK(!e.Has("id") || e.At("id").IsNull());
  // status + say(hello) reached the executor; calls rejected at the tool layer never do.
  CHECK_EQ(calls, 2);
}

static bool HasEvent(const BehaviorFrame& f, const std::string& name) {
  for (const auto& e : f.events) {
    if (e == name) return true;
  }
  return false;
}

static void TestBehavior() {
  std::printf("[behavior]\n");
  Behavior b;
  b.Reset(374.0f, 328.0f);  // same rest offset the app uses: pointer + (-26k, +8k)
  BehaviorInput in;
  in.dt = 0.016f;
  in.k = 1.0f;
  in.pointerX = 400.0f;
  in.pointerY = 320.0f;

  BehaviorFrame f = b.Tick(in);
  CHECK_EQ(std::string(b.VisualName()), std::string("sit"));
  CHECK(f.events.empty());

  // Regression: events pushed BETWEEN ticks (API / tray / hotkeys) must be
  // delivered by the next Tick instead of being wiped at its start.
  b.OnPet();
  f = b.Tick(in);
  CHECK(HasEvent(f, "pet"));
  CHECK_EQ(f.events.size(), static_cast<size_t>(1));
  f = b.Tick(in);
  CHECK(f.events.empty());

  // Explicit API action -> "action" then the action name, delivered once.
  CHECK(b.TriggerAction("roll", 0.0f, true));
  f = b.Tick(in);
  CHECK(HasEvent(f, "action"));
  CHECK(HasEvent(f, "roll"));
  CHECK_EQ(f.events.size(), static_cast<size_t>(2));
  CHECK(!b.TriggerAction("pause", 0.0f, true));
  f = b.Tick(in);
  CHECK(f.events.empty());

  // Hold actions keep the pose until their duration expires.
  CHECK(b.TriggerAction("sleep", 0.5f, true));
  f = b.Tick(in);
  CHECK(HasEvent(f, "sleep"));
  CHECK_EQ(std::string(b.VisualName()), std::string("sleep"));
  in.dt = 0.016f;
  for (int i = 0; i < 40; ++i) f = b.Tick(in);  // 0.64s > 0.5s hold
  CHECK(std::string(b.VisualName()) != std::string("sleep"));

  // Companion states emit events and transient ones fall back to idle.
  b.SetCompanion(CompanionState::Thinking, "分析中");
  f = b.Tick(in);
  CHECK(HasEvent(f, "companion.thinking"));
  CHECK(b.companion() == CompanionState::Thinking);
  b.SetCompanion(CompanionState::Done, "");
  f = b.Tick(in);
  CHECK(HasEvent(f, "companion.done"));
  CHECK(b.companion() == CompanionState::Idle);
  CHECK_EQ(b.bubbleTextNow(), std::string("搞定啦！"));
  b.SetCompanion(CompanionState::Error, "出错了");
  f = b.Tick(in);
  CHECK(HasEvent(f, "companion.error"));
  CHECK(b.companion() == CompanionState::Idle);
  b.SetCompanion(CompanionState::Idle, "");
  f = b.Tick(in);
  CHECK(HasEvent(f, "companion.idle"));

  // Paused engine ignores pet input entirely.
  b.SetPaused(true);
  b.OnPet();
  f = b.Tick(in);
  CHECK(f.events.empty());
  CHECK(b.paused());
  b.SetPaused(false);
}

int main() {
  std::printf("Forepaw unit tests\n");
  TestStrings();
  TestJson();
  TestConfig();
  TestZip();
  TestSkins();
  TestBehavior();
  TestPlugins();
  TestMcp();
  std::printf("\n%d passed, %d failed\n", g_passed, g_failed);
  return g_failed == 0 ? 0 : 1;
}