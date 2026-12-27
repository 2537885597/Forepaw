#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace fp {

enum class Pattern { Solid = 0, Tabby, Tuxedo, Calico, Point, Bicolor };
enum class Accessory { None = 0, Bell, Bow, Flower };

struct Skin {
  std::string id;       // safe ascii id
  std::string name;     // display name (utf8)
  std::string desc;     // short description (utf8)
  bool builtin = true;
  std::string dir;      // custom skin folder (empty for builtin)

  // ARGB colors.
  uint32_t fur = 0xFF2B2A33;
  uint32_t furDark = 0xFF1A1922;
  uint32_t furLight = 0xFF43414F;
  uint32_t accent = 0xFF565365;   // pattern color (white patches / stripes / points)
  uint32_t accent2 = 0xFFF09A4A;  // secondary patch color (calico orange)
  uint32_t earInner = 0xFFB9707F;
  uint32_t nose = 0xFFC97C8A;
  uint32_t mouth = 0xFF5D3945;
  uint32_t eyeOuter = 0xFFD98B1F;
  uint32_t eyeInner = 0xFFFFD465;
  uint32_t collar = 0xFF2E7D6B;
  uint32_t bell = 0xFFF2C14E;
  uint32_t pawPad = 0xFFE58E9C;
  uint32_t blush = 0xFFE88FA3;
  Pattern pattern = Pattern::Solid;
  Accessory accessory = Accessory::Bell;

  // Optional custom wav file names (relative to dir, plain file names only).
  std::string soundMeow, soundPurr, soundBell;
};

std::vector<Skin> BuiltinSkins();
const Skin* FindBuiltin(const std::string& id);
bool ParseColorHex(const std::string& text, uint32_t& out);
const char* PatternName(Pattern p);
const char* AccessoryName(Accessory a);
bool ParsePattern(const std::string& text, Pattern& out);
bool ParseAccessory(const std::string& text, Accessory& out);

// Validates a custom skin folder (skin.json + optional sounds) and returns the parsed skin.
bool LoadCustomSkin(const std::string& dir, Skin& out, std::string& err);
std::string SkinTemplateJson();
bool WriteSkinTemplate(const std::string& skinsDir);

class SkinRegistry {
 public:
  void Init(const std::string& skinsDir);
  bool Reload(const std::string& skinsDir);
  const Skin* Find(const std::string& id) const;
  const std::vector<Skin>& All() const { return skins_; }

 private:
  std::vector<Skin> skins_;
};

}  // namespace fp