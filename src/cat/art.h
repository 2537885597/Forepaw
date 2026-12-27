#pragma once

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <string>
#include <vector>

#include "cat/skin.h"

namespace fp {

enum class Anim { Sit = 0, Walk, Run, Swat, Drag, Roll, Sleep, Pet, Meow, Count };

const char* AnimName(Anim a);
bool AnimFromName(const std::string& name, Anim& out);

// Design-space canvas (cat is drawn in these "design units"; k = pixels per unit).
constexpr float kCanvasW = 320.0f;
constexpr float kCanvasH = 264.0f;
constexpr float kAnchorX = 160.0f;  // pointer-hotspot anchor inside the canvas
constexpr float kAnchorY = 216.0f;

// Medium size (scale 1.0) at 96 DPI -> k = 0.8 px/unit, cat is ~110 px tall.
inline float PxPerUnit(float sizeScale, int dpi) {
  return 0.8f * sizeScale * (static_cast<float>(dpi) / 96.0f);
}

struct HeartFx {
  float x = 0;      // design units relative to anchor
  float y = 0;
  float age = 0;
  float life = 1.3f;
  float size = 1.0f;
};

struct FxView {
  bool showMarker = false;
  float markerAlpha = 1.0f;
  float ringT = -1.0f;   // 0..1 click ring progress (<0 hidden)
  float noteT = -1.0f;   // 0..1 meow note progress (<0 hidden)
  std::vector<HeartFx> hearts;
  std::wstring bubbleText;
  float bubbleT = 0.0f;    // seconds since bubble shown
  float bubbleDur = 0.0f;  // total bubble duration in seconds
};

struct Pose {
  Anim anim = Anim::Sit;
  float t = 0;           // seconds in current animation
  float facing = 1;      // +1 right / -1 left (side animations)
  float gazeX = 0;       // -1..1 pupil offset
  float gazeY = 0;
  float blink = 0;       // 0 open .. 1 closed
  int eyeMode = 0;       // 0 normal, 1 happy, 2 sleepy
  float mouth = 0;       // 0..1 meow mouth
  float earTwitch = 0;   // -1..1
  float sad = 0;         // 0..1
  int swatPaw = 1;       // -1 left, +1 right, 0 both
  float rollAngle = 0;   // radians
  float breath = 0;      // -1..1
  float pop = 0;         // 1 -> 0 decay
  float petWiggle = 0;   // 0..1 petting
  float lookUp = 0;      // 0..1 thinking pose
};

// Draws the whole cat canvas in design units (canvas top-left is the origin).
void DrawScene(Gdiplus::Graphics& g, const Pose& pose, const Skin& skin, const FxView& fx);

// Draws the yarn ball into a 96x96 unit canvas (ball centred at 48,46).
void DrawYarn(Gdiplus::Graphics& g, float alpha, float rotation);

// Draws the app icon so that it fills the square bitmap.
void DrawIcon(Gdiplus::Bitmap& bmp, const Skin& skin);

}  // namespace fp