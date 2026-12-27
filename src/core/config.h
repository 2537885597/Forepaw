#pragma once

#include <string>

#include "core/json.h"

namespace fp {

struct Config {
  std::string skin = "qianqian";
  std::string size = "m";  // s | m | l | xl
  bool sounds = false;
  bool replaceCursor = true;
  bool showMarker = true;
  bool fullscreenRestore = true;
  bool autostart = false;
  bool pluginsEnabled = true;
  bool allowPluginScripts = false;
  int sleepAfterSec = 12;

  Json ToJson() const;
  static Config FromJson(const Json& j);
};

double ScaleForSize(const std::string& size);
std::string NormalizeSize(const std::string& size);
Config LoadConfig(const std::string& path);
bool SaveConfig(const std::string& path, const Config& cfg);

}  // namespace fp