#include "app/app.h"

#include <windowsx.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>

#include "app/resource.h"
#include "cat/art.h"
#include "core/common.h"
#include "ext/mcp.h"

namespace fp {

namespace {

const wchar_t* kMainClass = L"ForepawMainWindow";
constexpr UINT kMsgTray = WM_APP + 1;
constexpr UINT kMsgMouse = WM_APP + 2;
constexpr UINT kMsgApiTask = WM_APP + 3;
constexpr UINT kMsgQuit = WM_APP + 4;
constexpr UINT_PTR kTimerTick = 1;

constexpr int kCmdPause = 1001;
constexpr int kCmdSounds = 1002;
constexpr int kCmdReplaceCursor = 1003;
constexpr int kCmdShowMarker = 1004;
constexpr int kCmdFullscreen = 1005;
constexpr int kCmdAutostart = 1006;
constexpr int kCmdPluginsEnabled = 1007;
constexpr int kCmdPluginScripts = 1008;
constexpr int kCmdReloadPlugins = 1009;
constexpr int kCmdOpenPlugins = 1010;
constexpr int kCmdOpenSkins = 1011;
constexpr int kCmdReloadSkins = 1012;
constexpr int kCmdApiInfo = 1013;
constexpr int kCmdExit = 1014;
constexpr int kCmdSkinBase = 2000;
constexpr int kCmdSizeBase = 2200;

App* g_hookApp = nullptr;

using GetDpiForSystemFn = UINT(WINAPI*)();

int QuerySystemDpi() {
  static GetDpiForSystemFn fn = nullptr;
  static bool resolved = false;
  if (!resolved) {
    resolved = true;
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) fn = reinterpret_cast<GetDpiForSystemFn>(reinterpret_cast<void*>(GetProcAddress(user32, "GetDpiForSystem")));
  }
  UINT dpi = fn ? fn() : 96u;
  if (dpi < 72u) dpi = 96u;
  if (dpi > 480u) dpi = 480u;
  return static_cast<int>(dpi);
}

HttpResponse JsonResponse(const Json& j, int status = 200) {
  HttpResponse r;
  r.status = status;
  r.body = j.Dump();
  return r;
}

HttpResponse ErrorResponse(int status, const std::string& msg) {
  Json j = Json::MakeObject();
  j.Set("ok", false);
  j.Set("error", msg);
  return JsonResponse(j, status);
}

}  // namespace

App::App() = default;

App::~App() {
  if (running_) Shutdown();
}

int App::Run(HINSTANCE inst, const AppOptions& opts) {
  opts_ = opts;
  if (!Init(inst)) {
    Shutdown();
    return 1;
  }
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  running_ = false;
  Shutdown();
  return 0;
}

float App::NowSec() {
  LARGE_INTEGER c;
  QueryPerformanceCounter(&c);
  return static_cast<float>(static_cast<double>(c.QuadPart - qpcStart_.QuadPart) / static_cast<double>(qpcFreq_.QuadPart));
}

int App::Dpi() { return QuerySystemDpi(); }

float App::K() const { return PxPerUnit(ScaleForSize(cfg_.size), QuerySystemDpi()); }

const Skin* App::CurrentSkin() const {
  const Skin* sk = skins_.Find(cfg_.skin);
  if (!sk && !skins_.All().empty()) sk = &skins_.All().front();
  return sk;
}

void App::PushEventLog(const std::string& event, const char* key, const std::string& value) {
  Json e = Json::MakeObject();
  e.Set("event", event);
  e.Set("t", static_cast<double>(UnixMs()));
  if (key) e.Set(key, value);
  eventLog_.push_back(e);
  while (eventLog_.size() > 80) eventLog_.pop_front();
}

LRESULT CALLBACK App::StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  App* app = nullptr;
  if (msg == WM_NCCREATE) {
    auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
    app = static_cast<App*>(cs->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
  } else {
    app = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  }
  if (app) return app->WndProc(hwnd, msg, wp, lp);
  return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK App::MouseHookProc(int code, WPARAM wp, LPARAM lp) {
  App* app = g_hookApp;
  if (code == HC_ACTION && app && app->hwnd_ && !app->shuttingDown_) {
    auto* ms = reinterpret_cast<MSLLHOOKSTRUCT*>(lp);
    bool post = false;
    if (wp == WM_LBUTTONDOWN || wp == WM_LBUTTONUP) {
      post = true;
    } else if (wp == WM_MOUSEWHEEL) {
      post = true;
    } else if (wp == WM_MOUSEMOVE) {
      DWORD now = GetTickCount();
      if (app->leftDown_ || (now - app->lastMovePostTick_) >= 16) {
        app->lastMovePostTick_ = now;
        post = true;
      }
    }
    if (post) {
      LPARAM xy = MAKELPARAM(ms->pt.x, ms->pt.y);
      PostMessageW(app->hwnd_, kMsgMouse, wp, xy);
    }
  }
  return CallNextHookEx(nullptr, code, wp, lp);
}

LRESULT App::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  if (msg == kMsgTray) {
    UINT ev = LOWORD(lp);
    if (ev == WM_RBUTTONUP || ev == WM_CONTEXTMENU) ShowTrayMenu();
    else if (ev == WM_LBUTTONUP) behavior_.OnPet();
    else if (ev == WM_LBUTTONDBLCLK) ShowApiInfo();
    return 0;
  }
  if (msg == kMsgMouse) {
    HandleMouseMessage(wp, lp);
    return 0;
  }
  if (msg == kMsgApiTask) {
    std::unique_ptr<std::shared_ptr<ApiTask>> holder(reinterpret_cast<std::shared_ptr<ApiTask>*>(lp));
    std::shared_ptr<ApiTask> task = *holder;
    HttpResponse res;
    try {
      res = task->fn();
    } catch (...) {
      res = ErrorResponse(500, "internal error");
    }
    task->promise.set_value(std::move(res));
    return 0;
  }
  if (msg == kMsgQuit) {
    PostMessageW(hwnd, WM_CLOSE, 0, 0);
    return 0;
  }
  if (taskbarMsg_ != 0 && msg == taskbarMsg_) {
    if (!trayInstalled_) InstallTray();
    return 0;
  }
  switch (msg) {
    case WM_TIMER:
      if (wp == kTimerTick) {
        OnTick();
        return 0;
      }
      break;
    case WM_HOTKEY:
      if (wp == 1) {
        behavior_.OnPet();
        return 0;
      }
      if (wp == 2) {
        SetPaused(!pausedFlag_);
        return 0;
      }
      break;
    case WM_COMMAND:
      HandleCommand(LOWORD(wp));
      return 0;
    case WM_CLOSE:
      DestroyWindow(hwnd);
      return 0;
    case WM_DESTROY:
      KillTimer(hwnd, kTimerTick);
      if (pointer_.initialized()) pointer_.Restore();
      hwnd_ = nullptr;
      PostQuitMessage(0);
      return 0;
    case WM_ENDSESSION:
      if (pointer_.initialized()) pointer_.Restore();
      return 0;
    default:
      break;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

bool App::Init(HINSTANCE inst) {
  inst_ = inst;
  uiThreadId_ = GetCurrentThreadId();
  QueryPerformanceFrequency(&qpcFreq_);
  QueryPerformanceCounter(&qpcStart_);
  qpcLast_ = qpcStart_;
  g_hookApp = this;

  if (!opts_.dataDir.empty()) SetDataDirOverride(opts_.dataDir);
  dataDir_ = DataDir();
  EnsureDir(dataDir_);
  skinsDir_ = JoinPath(dataDir_, "skins");
  pluginsDir_ = JoinPath(dataDir_, "plugins");
  soundsDir_ = JoinPath(dataDir_, "sounds");
  EnsureDir(skinsDir_);
  EnsureDir(pluginsDir_);
  EnsureDir(soundsDir_);
  configPath_ = JoinPath(dataDir_, "config.json");
  serverJsonPath_ = JoinPath(dataDir_, "server.json");

  cfg_ = LoadConfig(configPath_);
  cfg_.size = NormalizeSize(cfg_.size);
  skins_.Init(skinsDir_);
  WriteSkinTemplate(skinsDir_);
  if (!skins_.Find(cfg_.skin)) {
    cfg_.skin = "qianqian";
    SaveConfig(configPath_, cfg_);
  }
  sound_.Init(soundsDir_);
  plugins_.Load(pluginsDir_, cfg_.allowPluginScripts);
  cursorSuspended_ = opts_.noPointer || !cfg_.replaceCursor;

  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = StaticWndProc;
  wc.hInstance = inst_;
  wc.lpszClassName = kMainClass;
  RegisterClassExW(&wc);
  hwnd_ = CreateWindowExW(0, kMainClass, L"Forepaw", WS_OVERLAPPEDWINDOW, 0, 0, 0, 0, nullptr, nullptr, inst_, this);
  if (!hwnd_) return false;
  taskbarMsg_ = RegisterWindowMessageW(L"TaskbarCreated");

  if (!catWin_.Create(inst_, 160, 132, L"Forepaw Cat", true)) return false;
  if (!yarnWin_.Create(inst_, 64, 64, L"Forepaw Yarn", true)) return false;
  if (!cursorCanvas_.Create(inst_, 160, 132, L"Forepaw Cursor Canvas", true)) return false;

  if (!opts_.noPointer) pointer_.Init();

  POINT pt{};
  GetCursorPos(&pt);
  const float k = K();
  behavior_.Reset(static_cast<float>(pt.x) - 26.0f * k, static_cast<float>(pt.y) + 8.0f * k);
  lastPtr_ = pt;

  server_.Start(kDefaultPort, kMaxPort, [this](const HttpRequest& req) { return HandleHttp(req); });
  if (server_.port() > 0) {
    Json sj = Json::MakeObject();
    sj.Set("port", server_.port());
    sj.Set("pid", static_cast<double>(GetCurrentProcessId()));
    sj.Set("version", kAppVersion);
    WriteTextFile(serverJsonPath_, sj.Dump());
  }

  if (!opts_.headless) {
    InstallTray();
    mouseHook_ = SetWindowsHookExW(WH_MOUSE_LL, MouseHookProc, inst_, 0);
    RegisterHotKey(hwnd_, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'F');
    RegisterHotKey(hwnd_, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'P');
  }

  running_ = true;
  SetTimer(hwnd_, kTimerTick, 16, nullptr);
  return true;
}

void App::Shutdown() {
  if (shuttingDown_) return;
  shuttingDown_ = true;
  running_ = false;
  if (hwnd_) KillTimer(hwnd_, kTimerTick);
  if (mouseHook_) {
    UnhookWindowsHookEx(mouseHook_);
    mouseHook_ = nullptr;
  }
  if (hwnd_) {
    UnregisterHotKey(hwnd_, 1);
    UnregisterHotKey(hwnd_, 2);
  }
  if (pointer_.initialized()) pointer_.Restore();
  sound_.Stop();
  server_.Stop();
  if (!serverJsonPath_.empty()) DeleteFileW(Widen(serverJsonPath_).c_str());
  RemoveTray();
  catWin_.Destroy();
  yarnWin_.Destroy();
  cursorCanvas_.Destroy();
  if (hwnd_) {
    DestroyWindow(hwnd_);
    hwnd_ = nullptr;
  }
  if (g_hookApp == this) g_hookApp = nullptr;
}

void App::OnTick() {
  if (!running_) return;
  LARGE_INTEGER now{};
  QueryPerformanceCounter(&now);
  float dt = static_cast<float>(static_cast<double>(now.QuadPart - qpcLast_.QuadPart) / static_cast<double>(qpcFreq_.QuadPart));
  qpcLast_ = now;
  dt = std::clamp(dt, 0.001f, 0.05f);
  fpsAccum_ += dt;
  ++fpsFrames_;
  if (fpsAccum_ >= 1.0f) {
    fps_ = static_cast<float>(fpsFrames_) / fpsAccum_;
    fpsAccum_ = 0.0f;
    fpsFrames_ = 0;
  }
  pluginBudget_ = 8.0f;
  const float nowSec = NowSec();

  POINT pt{};
  GetCursorPos(&pt);
  bool moved = false;
  if (!pointerInit_) {
    moved = true;
    pointerInit_ = true;
    lastPtr_ = pt;
  } else if (pt.x != lastPtr_.x || pt.y != lastPtr_.y) {
    moved = true;
    lastPtr_ = pt;
  }

  const float k = PxPerUnit(ScaleForSize(cfg_.size), Dpi());

  // Fullscreen polling (throttled to 4 Hz).
  fullscreenPollT_ += dt;
  if (fullscreenPollT_ >= 0.25f) {
    fullscreenPollT_ = 0.0f;
    bool fs = IsForegroundFullscreen();
    if (fs != fullscreenNow_) {
      fullscreenNow_ = fs;
      if (fs && cfg_.fullscreenRestore) {
        if (pointer_.initialized()) pointer_.Restore();
        lastCursorKey_.clear();
        lastCursorAnim_.clear();
      } else if (!fs) {
        ForceCursorRefresh();
      }
    }
  }

  BehaviorInput in;
  in.dt = dt;
  in.pointerX = static_cast<float>(pt.x);
  in.pointerY = static_cast<float>(pt.y);
  in.pointerMoved = moved;
  in.leftDown = leftDown_;
  in.k = k;
  in.sleepAfterSec = cfg_.sleepAfterSec;
  in.paused = pausedFlag_;
  in.showMarker = cfg_.showMarker;
  BehaviorFrame frame = behavior_.Tick(in);
  DispatchEvents(frame.events, frame);

  const Skin* skin = CurrentSkin();
  const bool hideOverlay = cfg_.fullscreenRestore && fullscreenNow_;

  if (!hideOverlay && skin) {
    const int cw = std::max(32, static_cast<int>(lroundf(kCanvasW * k)));
    const int ch = std::max(32, static_cast<int>(lroundf(kCanvasH * k)));
    if (catWin_.width() != cw || catWin_.height() != ch) {
      catWin_.Resize(cw, ch);
      lastCursorKey_.clear();
      lastCursorAnim_.clear();
    }
    catWin_.Render([&](Gdiplus::Graphics& g, int w, int h) {
      g.ScaleTransform(static_cast<float>(w) / kCanvasW, static_cast<float>(h) / kCanvasH);
      DrawScene(g, frame.pose, *skin, frame.fx);
    });
    const int wx = static_cast<int>(lroundf(frame.x - kAnchorX * k));
    const int wy = static_cast<int>(lroundf(frame.y - kAnchorY * k));
    catWin_.Present(wx, wy, 255);

    if (frame.showYarn) {
      const int yw = std::max(24, static_cast<int>(lroundf(96.0f * k)));
      if (yarnWin_.width() != yw || yarnWin_.height() != yw) yarnWin_.Resize(yw, yw);
      yarnWin_.Render([&](Gdiplus::Graphics& g, int w, int) {
        const float s = static_cast<float>(w) / 96.0f;
        g.ScaleTransform(s, s);
        DrawYarn(g, frame.yarnAlpha, frame.yarnRot);
      });
      const int yx = static_cast<int>(lroundf(frame.yarnX - 48.0f * k));
      const int yy = static_cast<int>(lroundf(frame.yarnY - 46.0f * k));
      yarnWin_.Present(yx, yy, 255);
    } else {
      yarnWin_.Hide();
    }
  } else {
    catWin_.Hide();
    yarnWin_.Hide();
  }

  if (!hideOverlay) UpdateSystemCursor(frame);

  (void)nowSec;
}

void App::UpdateSystemCursor(const BehaviorFrame& frame) {
  if (opts_.noPointer || !cfg_.replaceCursor || cursorSuspended_ || pausedFlag_) return;
  if (!pointer_.initialized()) return;
  if (fullscreenNow_ && cfg_.fullscreenRestore) return;

  const uint64_t nowMs = NowMs();
  const char* animName = AnimName(frame.pose.anim);
  const std::string anim = animName ? animName : "sit";
  const bool animChanged = (anim != lastCursorAnim_);
  if (!animChanged && (nowMs - lastCursorMs_) < 95) return;

  const float scale = static_cast<float>(ScaleForSize(cfg_.size));
  const float dpi = static_cast<float>(Dpi());
  const float kc = 0.56f * scale * dpi / 96.0f;
  const int cw = std::max(48, static_cast<int>(lroundf(kCanvasW * kc)));
  const int ch = std::max(40, static_cast<int>(lroundf(kCanvasH * kc)));
  const Skin* skin = CurrentSkin();
  if (!skin) return;
  if (cursorCanvas_.width() != cw || cursorCanvas_.height() != ch) cursorCanvas_.Resize(cw, ch);

  Pose p = frame.pose;
  p.pop = 0.0f;
  FxView fx;  // clean cursor: no marker, hearts, ring, note or bubble
  cursorCanvas_.Render([&](Gdiplus::Graphics& g, int w, int h) {
    g.ScaleTransform(static_cast<float>(w) / kCanvasW, static_cast<float>(h) / kCanvasH);
    DrawScene(g, p, *skin, fx);
  });
  const int hotX = static_cast<int>(lroundf(kAnchorX * kc));
  const int hotY = static_cast<int>(lroundf(kAnchorY * kc));
  if (pointer_.ApplyFromSurface(cursorCanvas_.pixels(), cw, ch, hotX, hotY)) {
    lastCursorMs_ = nowMs;
    lastCursorAnim_ = anim;
    lastCursorKey_ = anim + "|" + std::to_string(static_cast<int>(p.t * 10.0f));
  }
}

void App::ForceCursorRefresh() {
  lastCursorKey_.clear();
  lastCursorAnim_.clear();
  lastCursorMs_ = 0;
}

void App::DispatchEvents(const std::vector<std::string>& events, const BehaviorFrame& frame) {
  (void)frame;
  if (events.empty()) return;
  const Skin* skin = CurrentSkin();
  for (const auto& ev : events) {
    PushEventLog(ev);
    if (ev == "meow" && skin) sound_.Play(SoundKind::Meow, skin, cfg_.sounds);
    else if (ev == "pet" && skin) sound_.Play(SoundKind::Purr, skin, cfg_.sounds);
    else if (ev == "click" && skin) sound_.Play(SoundKind::Bell, skin, cfg_.sounds);

    if (!cfg_.pluginsEnabled || plugins_.Count() == 0) continue;
    const std::string cs = CompanionStateName(behavior_.companion());
    auto effects = plugins_.Dispatch(ev, cs);
    for (const auto& eff : effects) {
      if (pluginBudget_ <= 0.0f) break;
      pluginBudget_ -= 1.0f;
      if (!eff.say.empty()) behavior_.Say(eff.say, eff.saySec > 0.0f ? eff.saySec : 2.6f);
      if (!eff.action.empty()) behavior_.TriggerAction(eff.action, eff.actionSec, false);
      if (!eff.sound.empty() && skin) {
        if (eff.sound == "meow") sound_.Play(SoundKind::Meow, skin, cfg_.sounds);
        else if (eff.sound == "purr") sound_.Play(SoundKind::Purr, skin, cfg_.sounds);
        else if (eff.sound == "bell") sound_.Play(SoundKind::Bell, skin, cfg_.sounds);
      }
      PushEventLog("plugin.effect", "plugin", eff.pluginId);
    }
    if (plugins_.HasWebhooks()) {
      Json payload = Json::MakeObject();
      payload.Set("companion", cs);
      payload.Set("skin", cfg_.skin);
      payload.Set("source", "forepaw");
      plugins_.NotifyWebhooks(ev, payload);
    }
  }
}

void App::HandleMouseMessage(WPARAM wp, LPARAM lp) {
  if (shuttingDown_) return;
  const POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
  const float k = K();
  const float now = NowSec();
  if (wp == WM_LBUTTONDOWN) {
    leftDown_ = true;
    downPt_ = pt;
    downTime_ = now;
    dragStartedByUi_ = false;
    behavior_.OnLeftDown(static_cast<float>(pt.x), static_cast<float>(pt.y));
  } else if (wp == WM_MOUSEMOVE) {
    if (leftDown_) {
      behavior_.OnDragMove(static_cast<float>(pt.x), static_cast<float>(pt.y), k);
      if (behavior_.dragging()) dragStartedByUi_ = true;
    } else {
      if (now - shakeLastMove_ > 0.55f) {
        shakeDir_ = 0;
        shakeReversals_ = 0;
        shakeLast_ = pt;
        shakeLastMove_ = now;
        return;
      }
      const int dx = pt.x - shakeLast_.x;
      if (abs(dx) >= 12) {
        const int dir = dx > 0 ? 1 : -1;
        if (shakeDir_ != 0 && dir != shakeDir_) {
          if (now - shakeLastTurn_ <= 0.42f) {
            if (shakeReversals_ == 0) shakeReversals_ = 1;
            ++shakeReversals_;
          } else {
            shakeReversals_ = 1;
          }
          shakeLastTurn_ = now;
          if (shakeReversals_ >= 4) {
            behavior_.OnShakeBehavior(k);
            shakeReversals_ = 0;
            shakeDir_ = 0;
          }
        }
        shakeDir_ = dir;
        shakeLast_ = pt;
        shakeLastMove_ = now;
      }
    }
  } else if (wp == WM_LBUTTONUP) {
    const bool wasDown = leftDown_;
    leftDown_ = false;
    if (wasDown) {
      behavior_.OnDragMove(static_cast<float>(pt.x), static_cast<float>(pt.y), k);
      const bool wasDragging = behavior_.dragging() || dragStartedByUi_;
      behavior_.OnLeftUp(static_cast<float>(pt.x), static_cast<float>(pt.y), k);
      const float ddx = static_cast<float>(pt.x - downPt_.x);
      const float ddy = static_cast<float>(pt.y - downPt_.y);
      if (!wasDragging && (ddx * ddx + ddy * ddy) < 64.0f && (now - downTime_) < 0.55f) {
        behavior_.OnClick(static_cast<float>(pt.x), static_cast<float>(pt.y), k);
      }
    }
  } else if (wp == WM_MOUSEWHEEL) {
    behavior_.OnWheel();
  }
}

bool App::IsForegroundFullscreen() {
  HWND fg = GetForegroundWindow();
  if (!fg) return false;
  if (fg == hwnd_ || fg == catWin_.hwnd() || fg == yarnWin_.hwnd() || fg == cursorCanvas_.hwnd()) return false;
  wchar_t cls[80] = {0};
  GetClassNameW(fg, cls, 80);
  if (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0 || wcscmp(cls, L"Shell_TrayWnd") == 0 ||
      wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0) {
    return false;
  }
  const LONG_PTR style = GetWindowLongPtrW(fg, GWL_STYLE);
  if ((style & WS_CAPTION) == WS_CAPTION) return false;
  RECT r{};
  if (!GetWindowRect(fg, &r)) return false;
  HMONITOR mon = MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST);
  MONITORINFO mi{};
  mi.cbSize = sizeof(mi);
  if (!GetMonitorInfoW(mon, &mi)) return false;
  const RECT& mr = mi.rcMonitor;
  return r.left <= mr.left && r.top <= mr.top && r.right >= mr.right && r.bottom >= mr.bottom;
}

void App::SetPaused(bool p) {
  if (pausedFlag_ == p) return;
  pausedFlag_ = p;
  behavior_.SetPaused(p);
  PushEventLog(p ? "pause" : "resume");
  if (!p) ForceCursorRefresh();
}

void App::ApplyAutostart() {
  HKEY key = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &key) !=
      ERROR_SUCCESS) {
    return;
  }
  const wchar_t* name = L"Forepaw";
  if (cfg_.autostart) {
    std::wstring val = L"\"" + Widen(ExePath()) + L"\" --autostart";
    RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(val.c_str()),
                   static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t)));
  } else {
    RegDeleteValueW(key, name);
  }
  RegCloseKey(key);
}

void App::ApplyConfig(bool save) {
  cfg_.size = NormalizeSize(cfg_.size);
  if (!skins_.Find(cfg_.skin)) cfg_.skin = "qianqian";
  if (save) {
    SaveConfig(configPath_, cfg_);
    ApplyAutostart();
  }
  cursorSuspended_ = opts_.noPointer || !cfg_.replaceCursor;
  if (!opts_.noPointer) {
    if (cursorSuspended_) pointer_.Restore();
    else ForceCursorRefresh();
  }
}

bool App::SetSkin(const std::string& id, std::string& err) {
  if (!skins_.Find(id)) {
    err = "unknown skin: " + id;
    return false;
  }
  const bool changed = (cfg_.skin != id);
  cfg_.skin = id;
  if (changed) {
    ApplyConfig(true);
    PushEventLog("skin.changed", "skin", id);
  }
  ForceCursorRefresh();
  return true;
}

void App::ReloadSkins() {
  skins_.Reload(skinsDir_);
  WriteSkinTemplate(skinsDir_);
  if (!skins_.Find(cfg_.skin)) {
    cfg_.skin = "qianqian";
    SaveConfig(configPath_, cfg_);
  }
  ForceCursorRefresh();
  PushEventLog("skins.reloaded");
}

void App::ReloadPlugins() {
  plugins_.Load(pluginsDir_, cfg_.allowPluginScripts);
  PushEventLog("plugins.reloaded");
}

void App::InstallTray() {
  if (trayInstalled_) return;
  std::memset(&nid_, 0, sizeof(nid_));
  nid_.cbSize = sizeof(nid_);
  nid_.hWnd = hwnd_;
  nid_.uID = 1;
  nid_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  nid_.uCallbackMessage = kMsgTray;
  nid_.hIcon = LoadIconW(inst_, MAKEINTRESOURCEW(IDI_APP));
  if (!nid_.hIcon) nid_.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));  // IDI_APPLICATION
  wcscpy_s(nid_.szTip, L"Forepaw · 前前 — 右键打开菜单");
  trayInstalled_ = Shell_NotifyIconW(NIM_ADD, &nid_) == TRUE;
}

void App::RemoveTray() {
  if (!trayInstalled_) return;
  Shell_NotifyIconW(NIM_DELETE, &nid_);
  trayInstalled_ = false;
}

void App::ShowTrayMenu() {
  HMENU top = CreatePopupMenu();
  if (!top) return;
  auto item = [](HMENU m, UINT flags, UINT_PTR id, const std::wstring& text) {
    AppendMenuW(m, flags, id, text.c_str());
  };

  item(top, MF_STRING | (pausedFlag_ ? MF_CHECKED : 0), kCmdPause, pausedFlag_ ? L"继续跟随" : L"暂停跟随");
  AppendMenuW(top, MF_SEPARATOR, 0, nullptr);

  HMENU skinMenu = CreatePopupMenu();
  const auto& all = skins_.All();
  for (size_t i = 0; i < all.size() && i < 48; ++i) {
    std::wstring label = Widen(all[i].name + "  ·  " + all[i].id);
    item(skinMenu, MF_STRING | (all[i].id == cfg_.skin ? MF_CHECKED : 0), kCmdSkinBase + static_cast<int>(i), label);
  }
  AppendMenuW(skinMenu, MF_SEPARATOR, 0, nullptr);
  item(skinMenu, MF_STRING, kCmdOpenSkins, L"打开皮肤目录…");
  item(skinMenu, MF_STRING, kCmdReloadSkins, L"重新加载皮肤");
  AppendMenuW(top, MF_POPUP | MF_STRING, reinterpret_cast<UINT_PTR>(skinMenu), L"皮肤 (Skin)");

  HMENU sizeMenu = CreatePopupMenu();
  static const struct {
    const char* key;
    const wchar_t* label;
  } sizes[] = {{"s", L"小 S · 0.8×"}, {"m", L"中 M · 1.0×"}, {"l", L"大 L · 1.25×"}, {"xl", L"超大 XL · 1.5×"}};
  for (int i = 0; i < 4; ++i) {
    item(sizeMenu, MF_STRING | (cfg_.size == sizes[i].key ? MF_CHECKED : 0), kCmdSizeBase + i, sizes[i].label);
  }
  AppendMenuW(top, MF_POPUP | MF_STRING, reinterpret_cast<UINT_PTR>(sizeMenu), L"大小 (Size)");
  AppendMenuW(top, MF_SEPARATOR, 0, nullptr);

  item(top, MF_STRING | (cfg_.sounds ? MF_CHECKED : 0), kCmdSounds, L"声音（合成喵 / 呼噜 / 铃铛）");
  item(top, MF_STRING | (cfg_.replaceCursor ? MF_CHECKED : 0), kCmdReplaceCursor, L"把系统光标换成猫猫");
  item(top, MF_STRING | (cfg_.showMarker ? MF_CHECKED : 0), kCmdShowMarker, L"显示落点标记");
  item(top, MF_STRING | (cfg_.fullscreenRestore ? MF_CHECKED : 0), kCmdFullscreen, L"全屏时自动回避");
  item(top, MF_STRING | (cfg_.autostart ? MF_CHECKED : 0), kCmdAutostart, L"开机自启动");
  AppendMenuW(top, MF_SEPARATOR, 0, nullptr);

  HMENU plugMenu = CreatePopupMenu();
  item(plugMenu, MF_STRING | (cfg_.pluginsEnabled ? MF_CHECKED : 0), kCmdPluginsEnabled, L"启用插件");
  item(plugMenu, MF_STRING | (cfg_.allowPluginScripts ? MF_CHECKED : 0), kCmdPluginScripts, L"允许插件脚本（预留）");
  AppendMenuW(plugMenu, MF_SEPARATOR, 0, nullptr);
  item(plugMenu, MF_STRING, kCmdReloadPlugins, L"重新加载插件");
  item(plugMenu, MF_STRING, kCmdOpenPlugins, L"打开插件目录…");
  wchar_t plugLabel[96];
  swprintf_s(plugLabel, L"插件 (Plugins) · %zu", plugins_.Count());
  AppendMenuW(top, MF_POPUP | MF_STRING, reinterpret_cast<UINT_PTR>(plugMenu), plugLabel);
  AppendMenuW(top, MF_SEPARATOR, 0, nullptr);

  item(top, MF_STRING, kCmdApiInfo, L"API 与 MCP 信息…");
  item(top, MF_STRING, kCmdExit, L"退出（恢复系统光标）");

  POINT pt{};
  GetCursorPos(&pt);
  SetForegroundWindow(hwnd_);
  const int cmd = static_cast<int>(
      TrackPopupMenu(top, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd_, nullptr));
  PostMessageW(hwnd_, WM_NULL, 0, 0);
  DestroyMenu(top);
  if (cmd != 0) HandleCommand(cmd);
}

void App::HandleCommand(int id) {
  if (id >= kCmdSkinBase && id < kCmdSkinBase + 64) {
    const size_t idx = static_cast<size_t>(id - kCmdSkinBase);
    if (idx < skins_.All().size()) {
      std::string err;
      SetSkin(skins_.All()[idx].id, err);
    }
    return;
  }
  if (id >= kCmdSizeBase && id < kCmdSizeBase + 4) {
    static const char* sizes[] = {"s", "m", "l", "xl"};
    cfg_.size = sizes[id - kCmdSizeBase];
    ApplyConfig(true);
    return;
  }
  switch (id) {
    case kCmdPause: SetPaused(!pausedFlag_); break;
    case kCmdSounds: cfg_.sounds = !cfg_.sounds; ApplyConfig(true); break;
    case kCmdReplaceCursor: cfg_.replaceCursor = !cfg_.replaceCursor; ApplyConfig(true); break;
    case kCmdShowMarker: cfg_.showMarker = !cfg_.showMarker; ApplyConfig(true); break;
    case kCmdFullscreen: cfg_.fullscreenRestore = !cfg_.fullscreenRestore; ApplyConfig(true); break;
    case kCmdAutostart: cfg_.autostart = !cfg_.autostart; ApplyConfig(true); break;
    case kCmdPluginsEnabled: cfg_.pluginsEnabled = !cfg_.pluginsEnabled; ApplyConfig(true); break;
    case kCmdPluginScripts:
      cfg_.allowPluginScripts = !cfg_.allowPluginScripts;
      ApplyConfig(true);
      ReloadPlugins();
      break;
    case kCmdReloadPlugins: ReloadPlugins(); break;
    case kCmdOpenPlugins:
      EnsureDir(pluginsDir_);
      OpenFolder(pluginsDir_);
      break;
    case kCmdOpenSkins:
      EnsureDir(skinsDir_);
      WriteSkinTemplate(skinsDir_);
      OpenFolder(skinsDir_);
      break;
    case kCmdReloadSkins: ReloadSkins(); break;
    case kCmdApiInfo: ShowApiInfo(); break;
    case kCmdExit:
      if (hwnd_) PostMessageW(hwnd_, WM_CLOSE, 0, 0);
      break;
    default: break;
  }
}

void App::ShowApiInfo() {
  const int port = server_.port();
  std::wstring msg;
  msg += L"Forepaw 本地接口（仅监听 127.0.0.1，局域网和网页无法访问）\n\n";
  msg += L"• 状态:  http://127.0.0.1:" + std::to_wstring(port) + L"/v1/status\n";
  msg += L"• 动作:  POST /v1/action  {\"action\":\"roll\"}\n";
  msg += L"• 说话:  POST /v1/say  {\"text\":\"你好呀\"}\n";
  msg += L"• 伴侣:  POST /v1/companion  {\"state\":\"thinking\"}\n";
  msg += L"• 皮肤:  POST /v1/skins/select  {\"id\":\"lanlan\"}\n";
  msg += L"• MCP:   http://127.0.0.1:" + std::to_wstring(port) + L"/mcp （Streamable HTTP）\n";
  msg += L"• MCP (stdio):  \"Forepaw.exe\" --mcp\n\n";
  msg += L"除 /health 外，所有请求需带请求头：X-Forepaw-Client: 1\n";
  msg += L"完整文档见仓库 docs/API_MCP.md；也可运行 .\\install-skill.ps1 把 Skill 安装到你的 AI 客户端。\n\n";
  msg += L"数据目录：\n" + Widen(dataDir_);
  MessageBoxW(nullptr, msg.c_str(), L"Forepaw · API 与 MCP", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
}

// ---------------------------------------------------------------------------
// HTTP / MCP API
// ---------------------------------------------------------------------------

HttpResponse App::HandleHttp(const HttpRequest& req) {
  if (GetCurrentThreadId() == uiThreadId_ && hwnd_ && running_) return ExecOnUi(req);
  if (!hwnd_ || !running_) return ErrorResponse(503, "Forepaw is not ready");
  auto task = std::make_shared<ApiTask>();
  task->fn = [this, req]() { return ExecOnUi(req); };
  auto fut = task->promise.get_future();
  auto* holder = new std::shared_ptr<ApiTask>(task);
  if (!PostMessageW(hwnd_, kMsgApiTask, 0, reinterpret_cast<LPARAM>(holder))) {
    delete holder;
    return ErrorResponse(503, "cannot reach UI thread");
  }
  if (fut.wait_for(std::chrono::milliseconds(2800)) != std::future_status::ready) {
    return ErrorResponse(503, "Forepaw is busy");
  }
  return fut.get();
}

Json App::BuildStatus() {
  Json j = Json::MakeObject();
  j.Set("ok", true);
  j.Set("name", kAppName);
  j.Set("version", kAppVersion);
  j.Set("tagline", "开源猫猫鼠标 · 前前");
  j.Set("dataDir", dataDir_);
  const int port = server_.port();
  j.Set("port", port);
  j.Set("paused", pausedFlag_);
  j.Set("x", static_cast<double>(behavior_.x()));
  j.Set("y", static_cast<double>(behavior_.y()));
  j.Set("anim", behavior_.VisualName());
  j.Set("companion", CompanionStateName(behavior_.companion()));
  j.Set("bubble", behavior_.bubbleTextNow());
  j.Set("skin", cfg_.skin);
  const Skin* sk = CurrentSkin();
  j.Set("skinName", sk ? sk->name : std::string());
  j.Set("skinsCount", static_cast<int>(skins_.All().size()));
  j.Set("size", cfg_.size);
  j.Set("scale", ScaleForSize(cfg_.size));
  j.Set("k", static_cast<double>(K()));
  j.Set("dpi", Dpi());
  j.Set("cursorEnabled", !opts_.noPointer && cfg_.replaceCursor);
  j.Set("cursorReplaced", pointer_.replaced());
  j.Set("fullscreen", fullscreenNow_);
  j.Set("fps", static_cast<double>(fps_));
  j.Set("pluginsEnabled", cfg_.pluginsEnabled);
  j.Set("pluginsCount", static_cast<int>(plugins_.Count()));
  j.Set("config", cfg_.ToJson());
  Json ep = Json::MakeObject();
  const std::string base = "http://127.0.0.1:" + std::to_string(port);
  ep.Set("health", base + "/health");
  ep.Set("status", base + "/v1/status");
  ep.Set("action", base + "/v1/action");
  ep.Set("say", base + "/v1/say");
  ep.Set("companion", base + "/v1/companion");
  ep.Set("skins", base + "/v1/skins");
  ep.Set("config", base + "/v1/config");
  ep.Set("plugins", base + "/v1/plugins");
  ep.Set("events", base + "/v1/events");
  ep.Set("mcp", base + "/mcp");
  ep.Set("header", "X-Forepaw-Client: 1");
  j.Set("endpoints", ep);
  return j;
}

Json App::SkinsJson() {
  Json root = Json::MakeObject();
  root.Set("ok", true);
  Json arr = Json::MakeArray();
  for (const auto& s : skins_.All()) {
    Json j = Json::MakeObject();
    j.Set("id", s.id);
    j.Set("name", s.name);
    j.Set("desc", s.desc);
    j.Set("builtin", s.builtin);
    j.Set("pattern", PatternName(s.pattern));
    j.Set("accessory", AccessoryName(s.accessory));
    j.Set("active", s.id == cfg_.skin);
    arr.Push(j);
  }
  root.Set("skins", arr);
  return root;
}

bool App::ApplyConfigJson(const Json& args, std::string& err) {
  if (!args.IsObject()) {
    err = "config must be a JSON object";
    return false;
  }
  bool changed = false;
  if (args.Has("size")) {
    const std::string raw = ToLower(Trim(args.At("size").AsString()));
    if (raw != "s" && raw != "m" && raw != "l" && raw != "xl") {
      err = "size must be s|m|l|xl";
      return false;
    }
    if (cfg_.size != raw) {
      cfg_.size = raw;
      changed = true;
    }
  }
  auto boolField = [&](const char* key, bool& field) -> bool {
    if (!args.Has(key)) return true;
    if (!args.At(key).IsBool()) {
      err = std::string(key) + " must be a boolean";
      return false;
    }
    const bool v = args.At(key).AsBool();
    if (field != v) {
      field = v;
      changed = true;
    }
    return true;
  };
  if (!boolField("sounds", cfg_.sounds)) return false;
  if (!boolField("replaceCursor", cfg_.replaceCursor)) return false;
  if (!boolField("showMarker", cfg_.showMarker)) return false;
  if (!boolField("fullscreenRestore", cfg_.fullscreenRestore)) return false;
  if (!boolField("autostart", cfg_.autostart)) return false;
  if (!boolField("pluginsEnabled", cfg_.pluginsEnabled)) return false;
  if (!boolField("allowPluginScripts", cfg_.allowPluginScripts)) return false;
  if (args.Has("sleepAfterSec")) {
    if (!args.At("sleepAfterSec").IsNumber()) {
      err = "sleepAfterSec must be a number";
      return false;
    }
    const int v = std::clamp(args.At("sleepAfterSec").AsInt(12), 4, 600);
    if (cfg_.sleepAfterSec != v) {
      cfg_.sleepAfterSec = v;
      changed = true;
    }
  }
  if (args.Has("skin")) {
    const std::string id = args.At("skin").AsString();
    if (!skins_.Find(id)) {
      err = "unknown skin: " + id;
      return false;
    }
    if (cfg_.skin != id) {
      cfg_.skin = id;
      changed = true;
    }
  }
  if (changed || args.Size() > 0) {
    ApplyConfig(true);
    if (args.Has("allowPluginScripts")) ReloadPlugins();
  }
  return true;
}

bool App::ExecOp(const std::string& op, const Json& args, Json& result, std::string& err) {
  result = Json::MakeObject();
  if (op == "status") {
    result = BuildStatus();
    return true;
  }
  if (op == "skins") {
    result = SkinsJson();
    return true;
  }
  if (op == "events") {
    Json arr = Json::MakeArray();
    for (const auto& e : eventLog_) arr.Push(e);
    result.Set("ok", true);
    result.Set("events", arr);
    return true;
  }
  if (op == "plugins") {
    result = plugins_.ToJson();
    return true;
  }
  if (op == "reload_plugins") {
    ReloadPlugins();
    result = plugins_.ToJson();
    return true;
  }
  if (op == "reload") {
    ReloadSkins();
    ReloadPlugins();
    result.Set("ok", true);
    result.Set("skins", static_cast<int>(skins_.All().size()));
    result.Set("plugins", static_cast<int>(plugins_.Count()));
    return true;
  }
  if (op == "pause") {
    SetPaused(true);
    result.Set("ok", true);
    result.Set("paused", true);
    return true;
  }
  if (op == "resume") {
    SetPaused(false);
    result.Set("ok", true);
    result.Set("paused", false);
    return true;
  }
  if (op == "pet") {
    behavior_.OnPet();
    result.Set("ok", true);
    result.Set("anim", behavior_.VisualName());
    return true;
  }
  if (op == "quit") {
    if (hwnd_) PostMessageW(hwnd_, kMsgQuit, 0, 0);
    result.Set("ok", true);
    result.Set("bye", true);
    return true;
  }
  if (op == "action") {
    const std::string a = ToLower(Trim(args.At("action").AsString()));
    if (a.empty()) {
      err = "missing field: action";
      return false;
    }
    const float dur = static_cast<float>(std::clamp(args.At("duration").AsDouble(0.0), 0.0, 600.0));
    if (a == "pause") {
      SetPaused(true);
    } else if (a == "resume") {
      SetPaused(false);
    } else if (a == "reload") {
      ReloadSkins();
      ReloadPlugins();
    } else if (a == "quit") {
      if (hwnd_) PostMessageW(hwnd_, kMsgQuit, 0, 0);
    } else if (!behavior_.TriggerAction(a, dur, true)) {
      err = "unknown action: " + a + " (use sit/walk/run/swat/drag/roll/sleep/pet/meow/pause/resume/reload/quit)";
      return false;
    }
    result.Set("ok", true);
    result.Set("action", a);
    result.Set("anim", behavior_.VisualName());
    return true;
  }
  if (op == "say") {
    const std::string text = args.At("text").AsString();
    if (Trim(text).empty()) {
      err = "missing field: text";
      return false;
    }
    const float dur = static_cast<float>(std::clamp(args.At("duration").AsDouble(3.0), 0.8, 14.0));
    behavior_.Say(text, dur);
    result.Set("ok", true);
    result.Set("text", behavior_.bubbleTextNow());
    result.Set("duration", static_cast<double>(dur));
    return true;
  }
  if (op == "companion") {
    CompanionState cs;
    if (!CompanionStateFromName(args.At("state").AsString(), cs)) {
      err = "state must be idle|thinking|working|done|error";
      return false;
    }
    behavior_.SetCompanion(cs, args.At("text").AsString());
    result.Set("ok", true);
    result.Set("state", CompanionStateName(cs));
    result.Set("anim", behavior_.VisualName());
    return true;
  }
  if (op == "skin") {
    const std::string id = args.At("id").AsString();
    if (id.empty()) {
      err = "missing field: id";
      return false;
    }
    if (!SetSkin(id, err)) return false;
    result.Set("ok", true);
    result.Set("skin", cfg_.skin);
    return true;
  }
  if (op == "config") {
    if (!ApplyConfigJson(args, err)) return false;
    result = cfg_.ToJson();
    result.Set("ok", true);
    return true;
  }
  err = "unknown operation: " + op;
  return false;
}

HttpResponse App::ExecOnUi(const HttpRequest& req) {
  const std::string& m = req.method;
  const std::string& p = req.path;

  if (p == "/mcp" || p == "/v1/mcp") {
    if (m != "POST") return ErrorResponse(405, "use POST for /mcp");
    Json rpc;
    std::string perr;
    if (!Json::Parse(req.body, rpc, &perr) || (!rpc.IsObject() && !rpc.IsArray())) {
      return JsonResponse(McpError(Json(), -32700, "Parse error"));
    }
    OpExecutor exec = [this](const std::string& op, const Json& args, Json& result, std::string& err) {
      return ExecOp(op, args, result, err);
    };
    Json resp;
    if (rpc.IsArray()) {
      Json arr = Json::MakeArray();
      for (size_t i = 0; i < rpc.Size(); ++i) {
        Json one = McpHandle(rpc.At(i), exec);
        if (!one.IsNull()) arr.Push(one);
      }
      if (arr.Size() == 0) {
        HttpResponse r;
        r.status = 202;
        return r;
      }
      resp = arr;
    } else {
      resp = McpHandle(rpc, exec);
      if (resp.IsNull()) {
        HttpResponse r;
        r.status = 202;
        return r;
      }
    }
    return JsonResponse(resp);
  }

  if (m == "GET") {
    if (p == "/v1/status") return JsonResponse(BuildStatus());
    if (p == "/v1/skins") return JsonResponse(SkinsJson());
    if (p == "/v1/config") {
      Json j = cfg_.ToJson();
      j.Set("ok", true);
      return JsonResponse(j);
    }
    if (p == "/v1/plugins") return JsonResponse(plugins_.ToJson());
    if (p == "/v1/events") {
      Json res;
      std::string err;
      ExecOp("events", Json::MakeObject(), res, err);
      return JsonResponse(res);
    }
    return ErrorResponse(404, "not found");
  }
  if (m != "POST") return ErrorResponse(405, "method not allowed");

  Json body = Json::MakeObject();
  if (!Trim(req.body).empty()) {
    std::string perr;
    if (!Json::Parse(req.body, body, &perr) || !body.IsObject()) {
      return ErrorResponse(400, "request body must be a JSON object");
    }
  }
  auto exec = [&](const std::string& op, const Json& args) -> HttpResponse {
    Json res;
    std::string err;
    if (!ExecOp(op, args, res, err)) return ErrorResponse(400, err);
    return JsonResponse(res);
  };

  if (p == "/v1/action") return exec("action", body);
  if (p == "/v1/say") return exec("say", body);
  if (p == "/v1/companion") return exec("companion", body);
  if (p == "/v1/config") return exec("config", body);
  if (p == "/v1/skins/select") return exec("skin", body);
  if (p == "/v1/skins/reload" || p == "/v1/reload") return exec("reload", body);
  if (p == "/v1/plugins/reload") return exec("reload_plugins", body);
  if (p == "/v1/pause") {
    const bool paused = body.Has("paused") ? body.At("paused").AsBool(true) : true;
    return exec(paused ? "pause" : "resume", body);
  }
  return ErrorResponse(404, "not found");
}

}  // namespace fp