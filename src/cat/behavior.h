#pragma once

#include <string>
#include <vector>

#include "cat/art.h"

namespace fp {

// The behaviour state machine turns pointer / click / wheel / API input into a
// per-frame Pose + FxView plus window positions. It has no Windows dependencies
// and can be unit-tested head-less.

enum class CompanionState { Idle = 0, Thinking, Working, Done, Error };

const char* CompanionStateName(CompanionState s);
bool CompanionStateFromName(const std::string& name, CompanionState& out);

struct BehaviorInput {
  float dt = 0.016f;
  float pointerX = 0.0f;   // physical screen pixels
  float pointerY = 0.0f;
  bool pointerMoved = false;
  bool leftDown = false;
  float k = 0.64f;         // pixels per design unit
  int sleepAfterSec = 12;
  bool paused = false;
  bool showMarker = true;
};

struct BehaviorFrame {
  Pose pose;
  FxView fx;
  float x = 0.0f;          // cat anchor (screen physical px)
  float y = 0.0f;
  bool showYarn = false;
  float yarnX = 0.0f;      // yarn ball centre (screen physical px)
  float yarnY = 0.0f;
  float yarnRot = 0.0f;
  float yarnAlpha = 0.0f;
  std::vector<std::string> events;
};

class Behavior {
 public:
  Behavior();

  void Reset(float x, float y);
  void OnClick(float px, float py, float k);
  void OnWheel();
  void OnPet();
  void OnShakeBehavior(float k);
  void OnLeftDown(float px, float py);
  void OnLeftUp(float px, float py, float k);
  void OnDragMove(float px, float py, float k);

  // Explicit API / plugin actions. Returns false for unknown action names.
  bool TriggerAction(const std::string& name, float durationSec, bool byApi);
  void Say(const std::string& text, float durationSec);
  void SetCompanion(CompanionState state, const std::string& text);
  void SetPaused(bool paused);
  void StopHold();

  BehaviorFrame Tick(const BehaviorInput& in);

  bool paused() const { return paused_; }
  bool dragging() const { return dragging_; }
  bool sleeping() const { return visual() == Anim::Sleep; }
  Anim visual() const;
  const char* VisualName() const;
  CompanionState companion() const { return companion_; }
  void SetCompanionQuiet(CompanionState s) { companion_ = s; }
  float x() const { return x_; }
  float y() const { return y_; }
  bool bubbleVisible() const { return bubbleActive_ || compBubble(); }
  std::string bubbleTextNow() const;

 private:
  bool compBubble() const;
  std::string CompanionBubble() const;
  void setTransient(Anim a, float dur);
  void endTransient();
  void pushEvent(const std::string& e);
  void spawnHeart(float k, bool big);

  // Pose.
  float x_ = 0.0f, y_ = 0.0f;
  float facing_ = 1.0f;
  Anim baseVis_ = Anim::Sit;  // automatic pose when no transient / hold is active

  // Clocks.
  double clock_ = 0.0;
  float animT_ = 0.0f;
  float idleT_ = 0.0f;
  float blinkNext_ = 2.4f;
  float blinkT_ = -1.0f;
  float earNext_ = 3.1f;
  float earT_ = -1.0f;
  float pop_ = 0.0f;

  // Hold override from API ("sit"/"walk"/"run"/"sleep"/"drag").
  bool hasHold_ = false;
  Anim holdAnim_ = Anim::Sit;
  float holdT_ = 0.0f;  // <=0 : infinite

  // Transient animation (swat / roll / pet / meow / api short actions).
  bool hasTrans_ = false;
  Anim transAnim_ = Anim::Swat;
  float transT_ = 0.0f;
  float transDur_ = 0.3f;
  int swatPaw_ = 1;
  float ringT_ = -1.0f;
  float sadT_ = 0.0f;
  float petHeartT_ = 0.0f;

  // Dragging.
  bool dragging_ = false;
  bool leftHeld_ = false;
  float dragStartX_ = 0.0f, dragStartY_ = 0.0f;
  float yarnX_ = 0.0f, yarnY_ = 0.0f;
  float yarnVx_ = 0.0f, yarnVy_ = 0.0f;
  float yarnRot_ = 0.0f;
  float yarnAlpha_ = 0.0f;
  bool yarnActive_ = false;
  float yarnFadeT_ = 0.0f;

  // Hearts.
  std::vector<HeartFx> hearts_;

  // Bubble.
  bool bubbleActive_ = false;
  std::string bubbleText_;
  float bubbleT_ = 0.0f;
  float bubbleDur_ = 1.6f;

  // Companion (AI) state.
  CompanionState companion_ = CompanionState::Idle;
  std::string companionText_;
  float paceT_ = 0.0f;

  bool paused_ = false;
  std::vector<std::string> events_;
};

}  // namespace fp