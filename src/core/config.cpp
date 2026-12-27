#include "core/config.h"

#include <algorithm>

#include "core/common.h"

namespace fp {

Json Config::ToJson() const {
  Json j = Json::MakeObject();
  j.Set("skin", skin);
  j.Set("size", NormalizeSize(size));
  j.Set("sounds", sounds);
  j.Set("replaceCursor", replaceCursor);
  j.Set("showMarker", showMarker);
  j.Set("fullscreenRestore", fullscreenRestore);
  j.Set("autostart", autostart);
  j.Set("pluginsEnabled", pluginsEnabled);
  j.Set("allowPluginScripts", allowPluginScripts);
  j.Set("sleepAfterSec", sleepAfterSec);
  return j;
}

Config Config::FromJson(const Json& j) {
  Config c;
  if (!j.IsObject()) return c;
  if (j.At("skin").IsString() && IsSafeId(j.At("skin").AsString())) c.skin = j.At("skin").AsString();
  c.size = NormalizeSize(j.At("size").AsString("m"));
  c.sounds = j.At("sounds").AsBool(false);
  c.replaceCursor = j.At("replaceCursor").AsBool(true);
  c.showMarker = j.At("showMarker").AsBool(true);
  c.fullscreenRestore = j.At("fullscreenRestore").AsBool(true);
  c.autostart = j.At("autostart").AsBool(false);
  c.pluginsEnabled = j.At("pluginsEnabled").AsBool(true);
  c.allowPluginScripts = j.At("allowPluginScripts").AsBool(false);
  c.sleepAfterSec = std::clamp(j.At("sleepAfterSec").AsInt(12), 4, 600);
  return c;
}

double ScaleForSize(const std::string& size) {
  std::string s = NormalizeSize(size);
  if (s == "s") return 0.8;
  if (s == "l") return 1.25;
  if (s == "xl") return 1.5;
  return 1.0;
}

std::string NormalizeSize(const std::string& size) {
  std::string s = ToLower(Trim(size));
  if (s == "s" || s == "small" || s == "0.8") return "s";
  if (s == "l" || s == "large" || s == "1.25") return "l";
  if (s == "xl" || s == "xlarge" || s == "1.5") return "xl";
  return "m";
}

Config LoadConfig(const std::string& path) {
  std::string text;
  if (!ReadTextFile(path, text)) return Config();
  Json j;
  if (!Json::Parse(text, j)) return Config();
  return Config::FromJson(j);
}

bool SaveConfig(const std::string& path, const Config& cfg) {
  return WriteTextFile(path, cfg.ToJson().DumpPretty(2) + "\n");
}

}  // namespace fp