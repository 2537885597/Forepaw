#include "cat/behavior.h"

#include <algorithm>
#include <cmath>

#include "core/common.h"

namespace fp {

namespace {

constexpr float kLocalPi = 3.14159265358979323846f;
constexpr float kRestDx = -26.0f;  // design units: cat anchor sits left-below the pointer
constexpr float kRestDy = 8.0f;
constexpr float kDragDx = -10.0f;
constexpr float kDragDy = 6.0f;
constexpr float kYarnDx = 27.0f;   // yarn centre relative to anchor while dragging
constexpr float kYarnDy = -15.0f;

uint32_t& RngState() {
  static uint32_t s = 0x9E3779B9u;
  return s;
}

float Rand01() {
  uint32_t x = RngState();
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  RngState() = x;
  return static_cast<float>(x & 0xFFFFFFu) / 16777216.0f;
}

float RandRange(float a, float b) { return a + (b - a) * Rand01(); }

std::string SanitizeText(const std::string& in, size_t maxBytes = 160) {
  std::string out;
  out.reserve(std::min(in.size(), maxBytes));
  for (unsigned char c : in) {
    if (c == '\r' || c == '\n' || c == '\t') {
      if (!out.empty() && out.back() != ' ') out.push_back(' ');
      continue;
    }
    if (c < 0x20 || c == 0x7F) continue;
    out.push_back(static_cast<char>(c));
  }
  out = Trim(out);
  if (out.size() > maxBytes) {
    size_t cut = maxBytes;
    while (cut > 0 && (static_cast<unsigned char>(out[cut]) & 0xC0) == 0x80) --cut;
    out.resize(cut);
    out = Trim(out);
    if (out.size() + 3 <= maxBytes + 3) out += "…";
  }
  return out;
}

}  // namespace

const char* CompanionStateName(CompanionState s) {
  switch (s) {
    case CompanionState::Thinking: return "thinking";
    case CompanionState::Working: return "working";
    case CompanionState::Done: return "done";
    case CompanionState::Error: return "error";
    case CompanionState::Idle:
    default: return "idle";
  }
}

bool CompanionStateFromName(const std::string& name, CompanionState& out) {
  std::string n = ToLower(Trim(name));
  if (n == "idle" || n == "rest" || n == "stop") out = CompanionState::Idle;
  else if (n == "thinking" || n == "think" || n == "busy") out = CompanionState::Thinking;
  else if (n == "working" || n == "work" || n == "running") out = CompanionState::Working;
  else if (n == "done" || n == "success" || n == "finished") out = CompanionState::Done;
  else if (n == "error" || n == "fail" || n == "failed") out = CompanionState::Error;
  else return false;
  return true;
}

Behavior::Behavior() = default;

void Behavior::Reset(float x, float y) {
  x_ = x;
  y_ = y;
  facing_ = 1.0f;
}

void Behavior::pushEvent(const std::string& e) { events_.push_back(e); }

void Behavior::setTransient(Anim a, float dur) {
  hasTrans_ = true;
  transAnim_ = a;
  transT_ = 0.0f;
  transDur_ = std::max(0.08f, dur);
  animT_ = 0.0f;
  if (a == Anim::Pet) petHeartT_ = 0.0f;
}

void Behavior::endTransient() {
  hasTrans_ = false;
  transAnim_ = Anim::Sit;
  transT_ = 0.0f;
  ringT_ = -1.0f;
  animT_ = 0.0f;
  if (baseVis_ != Anim::Sleep) baseVis_ = Anim::Sit;
}

void Behavior::spawnHeart(float k, bool big) {
  HeartFx h;
  h.x = RandRange(-36.0f, 36.0f);
  h.y = RandRange(-128.0f, -72.0f);
  h.age = 0.0f;
  h.life = RandRange(1.1f, 1.45f);
  h.size = (big ? RandRange(1.05f, 1.3f) : RandRange(0.72f, 1.12f));
  hearts_.push_back(h);
  (void)k;
}

void Behavior::OnClick(float px, float py, float k) {
  if (paused_) return;
  (void)py;
  (void)k;
  if (baseVis_ == Anim::Sleep) {
    pop_ = 0.8f;
    pushEvent("wake");
  }
  idleT_ = 0.0f;
  hasHold_ = false;
  swatPaw_ = (px >= x_) ? 1 : -1;
  setTransient(Anim::Swat, 0.34f);
  ringT_ = 0.0f;
  pushEvent("click");
  pushEvent("swat");
}

void Behavior::OnWheel() {
  if (paused_ || dragging_) return;
  if (baseVis_ == Anim::Sleep) {
    pop_ = 0.8f;
    pushEvent("wake");
  }
  idleT_ = 0.0f;
  hasHold_ = false;
  setTransient(Anim::Meow, 0.64f);
  pushEvent("meow");
}

void Behavior::OnPet() {
  if (paused_) return;
  if (baseVis_ == Anim::Sleep) {
    pop_ = 0.8f;
    pushEvent("wake");
  }
  idleT_ = 0.0f;
  hasHold_ = false;
  setTransient(Anim::Pet, 1.55f);
  petHeartT_ = 0.0f;
  pushEvent("pet");
}

void Behavior::OnShakeBehavior(float k) {
  (void)k;
  if (paused_ || dragging_ || hasTrans_) return;
  if (baseVis_ == Anim::Sleep) {
    pop_ = 0.8f;
    pushEvent("wake");
  }
  idleT_ = 0.0f;
  hasHold_ = false;
  setTransient(Anim::Roll, 0.86f);
  pushEvent("roll");
}

void Behavior::OnLeftDown(float px, float py) {
  leftHeld_ = true;
  dragStartX_ = px;
  dragStartY_ = py;
}

void Behavior::OnDragMove(float px, float py, float k) {
  if (!leftHeld_ || paused_) return;
  if (!dragging_) {
    float dx = px - dragStartX_, dy = py - dragStartY_;
    if (dx * dx + dy * dy < (7.0f * 7.0f)) return;
    dragging_ = true;
    if (baseVis_ == Anim::Sleep) {
      pop_ = 0.8f;
      pushEvent("wake");
    }
    idleT_ = 0.0f;
    hasHold_ = false;
    hasTrans_ = false;
    ringT_ = -1.0f;
    yarnActive_ = true;
    yarnAlpha_ = 0.0f;
    yarnFadeT_ = 0.0f;
    yarnX_ = x_ + kYarnDx * k;
    yarnY_ = y_ + kYarnDy * k;
    yarnVx_ = 0.0f;
    yarnVy_ = 0.0f;
    float dxn = px - x_, dyn = py - y_;
    facing_ = (dxn >= 0.0f) ? 1.0f : -1.0f;
    (void)dyn;
    pushEvent("drag.start");
  }
}

void Behavior::OnLeftUp(float px, float py, float k) {
  (void)px;
  (void)py;
  (void)k;
  leftHeld_ = false;
  if (dragging_) {
    dragging_ = false;
    yarnFadeT_ = 0.0f;
    pushEvent("drag.end");
  }
}

bool Behavior::TriggerAction(const std::string& name, float durationSec, bool byApi) {
  (void)byApi;
  Anim a;
  if (!AnimFromName(name, a)) return false;
  idleT_ = 0.0f;
  if (baseVis_ == Anim::Sleep) {
    pop_ = 0.8f;
    pushEvent("wake");
  }
  std::string n = ToLower(Trim(name));
  bool holdType = (n == "sit" || n == "walk" || n == "run" || n == "drag" || n == "play" || n == "yarn" ||
                   n == "sleep" || n == "nap");
  if (holdType) {
    hasTrans_ = false;
    transAnim_ = Anim::Sit;
    ringT_ = -1.0f;
    hasHold_ = true;
    holdAnim_ = a;
    holdT_ = durationSec > 0.0f ? durationSec : 0.0f;
    animT_ = 0.0f;
    if (a == Anim::Sit) baseVis_ = Anim::Sit;
    if (a == Anim::Drag) yarnActive_ = false;
    pushEvent("action");
    pushEvent(AnimName(a));
    return true;
  }
  float d = durationSec > 0.0f ? durationSec
                               : (a == Anim::Swat ? 0.34f : (a == Anim::Roll ? 0.86f : (a == Anim::Pet ? 1.55f : 0.64f)));
  hasHold_ = false;
  setTransient(a, d);
  if (a == Anim::Swat) {
    swatPaw_ = 1;
    ringT_ = 0.0f;
  }
  pushEvent("action");
  pushEvent(AnimName(a));
  return true;
}

void Behavior::Say(const std::string& text, float durationSec) {
  std::string t = SanitizeText(text);
  if (t.empty()) return;
  bubbleText_ = t;
  bubbleT_ = 0.0f;
  bubbleDur_ = std::clamp(durationSec <= 0.0f ? 2.4f : durationSec, 0.8f, 14.0f);
  bubbleActive_ = true;
}

void Behavior::SetCompanion(CompanionState state, const std::string& text) {
  std::string t = SanitizeText(text);
  if (state == CompanionState::Done) {
    Say(t.empty() ? "搞定啦！" : t, 3.4f);
    hasHold_ = false;
    setTransient(Anim::Pet, 1.9f);
    companion_ = CompanionState::Idle;
    pushEvent("companion.done");
    return;
  }
  if (state == CompanionState::Error) {
    Say(t.empty() ? "呜…出错了" : t, 3.4f);
    hasHold_ = false;
    setTransient(Anim::Meow, 1.3f);
    sadT_ = 3.2f;
    companion_ = CompanionState::Idle;
    pushEvent("companion.error");
    return;
  }
  if (state == CompanionState::Idle) {
    companion_ = CompanionState::Idle;
    companionText_.clear();
    pushEvent("companion.idle");
    return;
  }
  if (baseVis_ == Anim::Sleep) {
    baseVis_ = Anim::Sit;
    animT_ = 0.0f;
    pop_ = 0.8f;
    pushEvent("wake");
  }
  companion_ = state;
  companionText_ = t;
  idleT_ = 0.0f;
  hasHold_ = false;
  if (state == CompanionState::Thinking) {
    hasTrans_ = false;
    ringT_ = -1.0f;
    baseVis_ = Anim::Sit;
    animT_ = 0.0f;
  } else if (state == CompanionState::Working) {
    hasTrans_ = false;
    ringT_ = -1.0f;
    paceT_ = 0.0f;
  }
  pushEvent(std::string("companion.") + CompanionStateName(state));
}

void Behavior::SetPaused(bool paused) {
  paused_ = paused;
  if (paused_) {
    dragging_ = false;
    leftHeld_ = false;
  }
}

void Behavior::StopHold() {
  hasHold_ = false;
  holdT_ = 0.0f;
}

bool Behavior::compBubble() const {
  return (companion_ == CompanionState::Thinking || companion_ == CompanionState::Working) && !companionText_.empty();
}

std::string Behavior::bubbleTextNow() const {
  if (bubbleActive_) return bubbleText_;
  if (compBubble()) return companionText_;
  return std::string();
}

Anim Behavior::visual() const {
  if (hasTrans_) return transAnim_;
  if (hasHold_) return holdAnim_;
  return baseVis_;
}

const char* Behavior::VisualName() const { return AnimName(visual()); }

std::string Behavior::CompanionBubble() const {
  if (companionText_.empty()) {
    if (companion_ == CompanionState::Thinking) return "让我想想…";
    if (companion_ == CompanionState::Working) return "处理中…";
    return std::string();
  }
  return companionText_;
}

BehaviorFrame Behavior::Tick(const BehaviorInput& in) {
  BehaviorFrame fr;
  // NOTE: events_ is NOT cleared here. Events pushed between ticks (API calls,
  // tray clicks, hotkeys, mouse hook, companion state) must survive until the
  // next Tick returns them; the end of Tick takes and clears the queue.
  const float dt = std::clamp(in.dt, 0.0f, 0.05f);
  const float k = std::max(0.2f, in.k);
  clock_ += dt;
  animT_ += dt;

  // ---- independent timers ----
  if (sadT_ > 0.0f) sadT_ = std::max(0.0f, sadT_ - dt);
  if (pop_ > 0.0f) pop_ = std::max(0.0f, pop_ - dt * 3.2f);

  blinkNext_ -= dt;
  float blink = 0.0f;
  if (blinkT_ >= 0.0f) {
    blinkT_ += dt;
    if (blinkT_ >= 0.14f) {
      blinkT_ = -1.0f;
      blinkNext_ = RandRange(2.0f, 4.8f);
    } else {
      blink = sinf((blinkT_ / 0.14f) * kLocalPi);
    }
  } else if (blinkNext_ <= 0.0f) {
    blinkT_ = 0.0f;
  }

  earNext_ -= dt;
  float earTwitch = 0.0f;
  if (earT_ >= 0.0f) {
    earT_ += dt;
    if (earT_ >= 0.32f) {
      earT_ = -1.0f;
      earNext_ = RandRange(2.4f, 6.0f);
    } else {
      earTwitch = sinf((earT_ / 0.32f) * kLocalPi) * 0.9f;
    }
  } else if (earNext_ <= 0.0f) {
    earT_ = 0.0f;
  }

  if (hasHold_ && holdT_ > 0.0f) {
    holdT_ -= dt;
    if (holdT_ <= 0.0f) hasHold_ = false;
  }
  if (hasTrans_) {
    transT_ += dt;
    if (transAnim_ == Anim::Pet) {
      petHeartT_ -= dt;
      while (petHeartT_ <= 0.0f) {
        spawnHeart(k, false);
        petHeartT_ += 0.16f;
      }
    }
    if (transT_ >= transDur_) endTransient();
  }
  if (ringT_ >= 0.0f) {
    ringT_ += dt / 0.45f;
    if (ringT_ >= 1.0f) ringT_ = -1.0f;
  }

  // Hearts fade.
  for (auto& h : hearts_) h.age += dt;
  hearts_.erase(std::remove_if(hearts_.begin(), hearts_.end(),
                               [](const HeartFx& h) { return h.age < 0.0f || h.age > h.life; }),
                hearts_.end());

  const bool asleep = (baseVis_ == Anim::Sleep) && !hasTrans_ && !hasHold_ && !dragging_ && companion_ == CompanionState::Idle;

  // ---- wake / idle tracking ----
  if (in.pointerMoved) {
    if (baseVis_ == Anim::Sleep && !hasTrans_ && !hasHold_ && !dragging_) {
      if (visual() == Anim::Sleep) {
        pop_ = 0.85f;
        pushEvent("wake");
      }
      baseVis_ = Anim::Sit;
      animT_ = 0.0f;
    }
    idleT_ = 0.0f;
  }

  // ---- automatic movement ----
  if (in.paused) {
    // frozen in place; only idle animations continue
  } else if (dragging_) {
    float tx = in.pointerX + kDragDx * k;
    float ty = in.pointerY + kDragDy * k;
    float a = std::min(1.0f, dt * 16.0f);
    float prevYx = yarnX_;
    x_ += (tx - x_) * a;
    y_ += (ty - y_) * a;
    float ytx = x_ + kYarnDx * k;
    float yty = y_ + kYarnDy * k;
    yarnX_ += (ytx - yarnX_) * std::min(1.0f, dt * 20.0f);
    yarnY_ += (yty - yarnY_) * std::min(1.0f, dt * 20.0f);
    if (dt > 0.0001f) {
      float instVx = (yarnX_ - prevYx) / dt;
      yarnVx_ = yarnVx_ * 0.72f + instVx * 0.28f;
      yarnVy_ = 0.0f;
    }
    yarnRot_ += (yarnX_ - prevYx) / (15.0f * k);
    yarnAlpha_ = std::min(1.0f, yarnAlpha_ + dt * 6.0f);
    float odx = in.pointerX - x_;
    if (fabsf(odx) > 4.0f) facing_ = odx >= 0.0f ? 1.0f : -1.0f;
    idleT_ = 0.0f;
    baseVis_ = Anim::Drag;
  } else if (hasHold_) {
    idleT_ = 0.0f;
  } else if (asleep) {
    // stay asleep until the pointer moves
  } else {
    float restX = in.pointerX + kRestDx * k;
    float restY = in.pointerY + kRestDy * k;
    float tx = restX;
    float ty = restY;
    if (companion_ == CompanionState::Working) {
      paceT_ += dt;
      tx = restX + sinf(paceT_ * 1.9f) * 92.0f * k;
      ty = restY - fabsf(sinf(paceT_ * 1.9f)) * 4.0f * k;
    }
    float dx = tx - x_;
    float dy = ty - y_;
    float dist = sqrtf(dx * dx + dy * dy);
    const float farDist = 300.0f * k;
    const float nearDist = 5.0f * k;
    const bool allowAuto = !hasTrans_;
    if (dist > nearDist && allowAuto) {
      float speed = (dist > farDist) ? 360.0f * k : 165.0f * k;
      if (companion_ == CompanionState::Thinking && !hasTrans_) {
        // thinking: stroll back to rest pose only, then sit and look up
        speed = 165.0f * k;
      }
      float step = speed * dt;
      if (step >= dist) {
        x_ = tx;
        y_ = ty;
      } else {
        x_ += dx / dist * step;
        y_ += dy / dist * step;
      }
      if (companion_ != CompanionState::Working) {
        facing_ = dx >= 0.0f ? 1.0f : -1.0f;
      } else if (fabsf(dx) > 2.0f * k) {
        facing_ = dx >= 0.0f ? 1.0f : -1.0f;
      }
      Anim mv = (dist > farDist) ? Anim::Run : Anim::Walk;
      if (mv != baseVis_) {
        baseVis_ = mv;
        animT_ = 0.0f;
      }
      idleT_ = 0.0f;
    } else {
      if (baseVis_ == Anim::Walk || baseVis_ == Anim::Run) {
        baseVis_ = Anim::Sit;
        animT_ = 0.0f;
      }
      if (companion_ == CompanionState::Thinking) {
        if (baseVis_ != Anim::Sit) {
          baseVis_ = Anim::Sit;
          animT_ = 0.0f;
        }
      } else if (companion_ == CompanionState::Idle && !hasTrans_) {
        idleT_ += dt;
        if (in.sleepAfterSec > 0 && idleT_ >= static_cast<float>(in.sleepAfterSec) && baseVis_ != Anim::Sleep) {
          baseVis_ = Anim::Sleep;
          animT_ = 0.0f;
          pushEvent("sleep");
        }
      }
    }
  }

  // ---- yarn inertia ----
  if (!dragging_ && yarnActive_) {
    yarnX_ += yarnVx_ * dt;
    yarnY_ += yarnVy_ * dt;
    float damp = expf(-2.7f * dt);
    yarnVx_ *= damp;
    yarnVy_ *= damp;
    yarnRot_ += (yarnVx_ * dt) / (15.0f * k);
    yarnFadeT_ += dt;
    if (yarnFadeT_ > 0.35f) {
      yarnAlpha_ -= dt / 1.1f;
      if (yarnAlpha_ <= 0.0f) {
        yarnAlpha_ = 0.0f;
        yarnActive_ = false;
      }
    }
  }

  // ---- pose ----
  Anim vis = visual();
  Pose& p = fr.pose;
  p = Pose();
  p.anim = vis;
  p.t = hasTrans_ ? transT_ : animT_;
  p.facing = facing_;
  p.breath = sinf(static_cast<float>(clock_) * 2.1f) * 0.55f;
  p.gazeX = std::clamp((in.pointerX - x_) / (150.0f * k), -1.0f, 1.0f);
  p.gazeY = std::clamp((in.pointerY - (y_ - 70.0f * k)) / (150.0f * k), -1.0f, 1.0f);
  p.blink = (vis == Anim::Sleep) ? 0.0f : blink;
  p.earTwitch = earTwitch;
  p.sad = sadT_ > 0.0f ? 1.0f : 0.0f;
  p.pop = pop_;

  float noteT = -1.0f;
  switch (vis) {
    case Anim::Walk:
    case Anim::Run:
      p.t = animT_;
      p.gazeX = facing_ * 0.55f;
      p.gazeY = -0.05f;
      break;
    case Anim::Drag:
      p.t = animT_;
      if (!dragging_) {
        // manual API "drag" hold: gentle in-place kneading
      }
      break;
    case Anim::Swat:
      p.t = transT_;
      p.swatPaw = swatPaw_;
      p.eyeMode = 0;
      break;
    case Anim::Roll: {
      if (hasTrans_) {
        float u = std::clamp(transT_ / transDur_, 0.0f, 1.0f);
        float e = (u < 0.5f) ? (2.0f * u * u) : (1.0f - 2.0f * (1.0f - u) * (1.0f - u));
        p.rollAngle = 2.0f * 3.14159265f * e;
        p.t = transT_;
      } else {
        p.rollAngle = fmodf(animT_ * 3.6f, 2.0f * 3.14159265f);
        p.t = fmodf(animT_, 0.8f);
      }
      break;
    }
    case Anim::Sleep:
      p.t = animT_;
      p.eyeMode = 2;
      p.breath = sinf(static_cast<float>(clock_) * 1.15f);
      p.gazeX = 0.0f;
      p.gazeY = 0.0f;
      break;
    case Anim::Pet:
      p.t = hasTrans_ ? transT_ : animT_;
      p.eyeMode = 1;
      p.petWiggle = 1.0f;
      break;
    case Anim::Meow:
      p.t = hasTrans_ ? transT_ : animT_;
      p.mouth = std::min(1.0f, p.t / 0.07f) * std::clamp(1.0f - (p.t - 0.28f) / 0.24f, 0.0f, 1.0f);
      if (p.mouth < 0.05f && !hasTrans_) p.mouth = 0.9f;
      noteT = hasTrans_ ? (transT_ / 0.9f) : (fmodf(animT_, 0.9f) / 0.9f);
      if (noteT >= 1.0f) noteT = -1.0f;
      break;
    case Anim::Sit:
    default:
      p.t = animT_;
      if (companion_ == CompanionState::Thinking) {
        p.lookUp = 1.0f;
        p.gazeX = std::clamp(p.gazeX, -0.2f, 0.2f);
        p.gazeY = -0.65f;
      }
      break;
  }

  // ---- effects ----
  FxView& fx = fr.fx;
  fx.showMarker = in.showMarker;
  fx.markerAlpha = 0.95f;
  fx.ringT = (ringT_ >= 0.0f && ringT_ < 1.0f) ? ringT_ : -1.0f;
  fx.noteT = noteT;
  fx.hearts = hearts_;

  if (bubbleActive_) {
    bubbleT_ += dt;
    if (bubbleT_ >= bubbleDur_) {
      bubbleActive_ = false;
    } else {
      fx.bubbleText = Widen(bubbleText_);
      fx.bubbleT = bubbleT_;
      fx.bubbleDur = bubbleDur_;
    }
  }
  if (!bubbleActive_ && compBubble() && vis != Anim::Sleep) {
    fx.bubbleText = Widen(CompanionBubble());
    fx.bubbleT = 0.3f;
    fx.bubbleDur = 1.8f;
  }

  // ---- positions ----
  fr.x = x_;
  fr.y = y_;
  if ((dragging_ || yarnActive_) && yarnAlpha_ > 0.01f) {
    fr.showYarn = true;
    fr.yarnX = yarnX_;
    fr.yarnY = yarnY_;
    fr.yarnRot = yarnRot_;
    fr.yarnAlpha = std::clamp(yarnAlpha_, 0.0f, 1.0f);
  }

  fr.events = events_;
  events_.clear();
  return fr;
}

}  // namespace fp