#pragma once

#ifndef _WINSOCK2API_
#include <winsock2.h>
#endif
#include <windows.h>
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>

#include <deque>
#include <future>
#include <memory>
#include <string>
#include <vector>

#include "cat/behavior.h"
#include "cat/skin.h"
#include "cat/sound.h"
#include "core/config.h"
#include "core/json.h"
#include "ext/http_server.h"
#include "ext/plugins.h"
#include "platform/layered.h"
#include "platform/pointer.h"

namespace fp {

struct AppOptions {
  bool noPointer = false;
  bool headless = false;
  bool silent = false;
  std::string dataDir;
};

// The Forepaw desktop application: layered cat window, global mouse hook, tray icon,
// hotkeys, system cursor replacement, behaviour tick and the local HTTP/MCP API.
class App {
 public:
  App();
  ~App();

  int Run(HINSTANCE inst, const AppOptions& opts);

 private:
  struct ApiTask {
    std::function<HttpResponse()> fn;
    std::promise<HttpResponse> promise;
  };

  static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
  static LRESULT CALLBACK MouseHookProc(int code, WPARAM wp, LPARAM lp);
  LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

  bool Init(HINSTANCE inst);
  void Shutdown();
  void OnTick();
  void HandleMouseMessage(WPARAM wp, LPARAM lp);
  void HandleCommand(int id);
  void ShowTrayMenu();
  void InstallTray();
  void RemoveTray();
  void ShowApiInfo();

  // --- API (all commands run on the UI thread) ---
  HttpResponse HandleHttp(const HttpRequest& req);
  HttpResponse ExecOnUi(const HttpRequest& req);
  bool ExecOp(const std::string& op, const Json& args, Json& result, std::string& err);
  bool ApplyConfigJson(const Json& args, std::string& err);
  Json BuildStatus();
  Json SkinsJson();
  void DispatchEvents(const std::vector<std::string>& events, const BehaviorFrame& frame);
  void PushEventLog(const std::string& event, const char* key = nullptr, const std::string& value = std::string());

  void ApplyConfig(bool save);
  bool SetSkin(const std::string& id, std::string& err);
  void SetPaused(bool p);
  void ReloadPlugins();
  void ReloadSkins();
  void ApplyAutostart();
  void ForceCursorRefresh();
  void UpdateSystemCursor(const BehaviorFrame& frame);
  bool IsForegroundFullscreen();
  int Dpi();
  float NowSec();
  float K() const;
  const Skin* CurrentSkin() const;

  HINSTANCE inst_ = nullptr;
  AppOptions opts_;
  HWND hwnd_ = nullptr;
  HHOOK mouseHook_ = nullptr;
  UINT taskbarMsg_ = 0;
  NOTIFYICONDATAW nid_{};
  bool trayInstalled_ = false;
  bool shuttingDown_ = false;
  bool running_ = false;
  DWORD uiThreadId_ = 0;

  std::string dataDir_, configPath_, skinsDir_, pluginsDir_, soundsDir_, serverJsonPath_;
  Config cfg_;
  SkinRegistry skins_;
  Behavior behavior_;
  SoundPlayer sound_;
  PluginManager plugins_;

  LayeredWindow catWin_, yarnWin_, cursorCanvas_;
  PointerManager pointer_;
  HttpServer server_;

  // Timing
  LARGE_INTEGER qpcFreq_{};
  LARGE_INTEGER qpcStart_{};
  LARGE_INTEGER qpcLast_{};
  float fpsAccum_ = 0.0f;
  int fpsFrames_ = 0;
  float fps_ = 0.0f;

  // Mouse / pointer state
  bool pointerInit_ = false;
  POINT lastPtr_{};
  bool leftDown_ = false;
  bool dragStartedByUi_ = false;
  POINT downPt_{};
  float downTime_ = 0.0f;
  DWORD lastMovePostTick_ = 0;
  POINT shakeLast_{};
  int shakeDir_ = 0;
  float shakeLastTurn_ = -10.0f;
  float shakeLastMove_ = -10.0f;
  int shakeReversals_ = 0;

  // Cursor management
  std::string lastCursorKey_;
  std::string lastCursorAnim_;
  uint64_t lastCursorMs_ = 0;
  bool cursorSuspended_ = false;

  // Fullscreen avoidance
  float fullscreenPollT_ = 0.0f;
  bool fullscreenNow_ = false;

  bool pausedFlag_ = false;
  float pluginBudget_ = 8.0f;
  std::deque<Json> eventLog_;
};

}  // namespace fp