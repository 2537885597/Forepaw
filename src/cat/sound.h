#pragma once

#include <string>

#include "cat/skin.h"

namespace fp {

enum class SoundKind { Meow = 0, Purr, Bell };

// Generates tiny synthesized WAV files into `dir` when they are missing.
void EnsureDefaultSounds(const std::string& dir);

// Resolves the wav to play for this skin (custom skin wav first, then built-in synth).
std::string SoundPathFor(SoundKind kind, const Skin* skin, const std::string& soundDir);

// Plays optional UI sounds asynchronously. Sound is off by default (config.sounds).
class SoundPlayer {
 public:
  void Init(const std::string& soundDir);
  void Play(SoundKind kind, const Skin* skin, bool enabled);
  void Stop();

 private:
  std::string dir_;
};

}  // namespace fp