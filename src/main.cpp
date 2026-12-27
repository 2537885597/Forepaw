#include "app/app.h"

#include <gdiplus.h>

#include <string>

#include "core/common.h"
#include "core/http_client.h"
#include "ext/mcp.h"
#include "platform/pointer.h"

using namespace fp;

namespace {

bool g_noDialog = false;  // --no-dialog: never fall back to a MessageBox (used by installers/scripts)

void PrintToConsole(const std::wstring& text) {
  // 1) stdout redirected to a pipe or a file (e.g. `$v = & Forepaw.exe --version`
  //    in PowerShell / scripts / CI): write UTF-8 bytes so callers can capture it.
  HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
  if (out && out != INVALID_HANDLE_VALUE) {
    DWORD type = GetFileType(out);
    if (type == FILE_TYPE_PIPE || type == FILE_TYPE_DISK) {
      const std::string utf8 = Narrow(text);
      DWORD written = 0;
      WriteFile(out, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
      return;
    }
  }
  // 2) Interactive console (cmd / Windows Terminal): attach to the parent console.
  if (AttachConsole(ATTACH_PARENT_PROCESS)) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE) {
      DWORD written = 0;
      WriteConsoleW(h, text.c_str(), static_cast<DWORD>(text.size()), &written, nullptr);
    }
    FreeConsole();
    return;
  }
  // 3) No console and no redirection (e.g. Win+R / double-click): show a dialog,
  //    unless the caller asked for non-interactive output (--no-dialog).
  if (!g_noDialog) MessageBoxW(nullptr, text.c_str(), L"Forepaw", MB_OK | MB_ICONINFORMATION);
}

const wchar_t* kHelpText =
    L"Forepaw 1.0.0 — 开源猫猫鼠标（前前 · 黑英短）\r\n"
    L"\r\n"
    L"用法: Forepaw.exe [选项]\r\n"
    L"  --no-pointer       不替换系统光标（只显示桌面猫猫）\r\n"
    L"  --headless         无托盘/热键/鼠标钩子的精简模式（测试用，API 仍可用）\r\n"
    L"  --data-dir <dir>   使用指定数据目录（默认 %LOCALAPPDATA%\\Forepaw）\r\n"
    L"  --restore          仅恢复 Windows 默认系统光标后退出\r\n"
    L"  --quit             让正在运行的 Forepaw 退出并恢复系统光标\r\n"
    L"  --mcp              以 MCP stdio 桥接模式运行（把 stdin 的 JSON-RPC 转发到本机 API）\r\n"
    L"  --version          显示版本号\r\n"
    L"  --help             显示本帮助\r\n"
    L"\r\n"
    L"运行后：猫猫会跟着鼠标走，点击时挥爪，按住左键拖动会推毛线球，滚轮会喵一声，\r\n"
    L"快速左右晃动鼠标会翻滚，静置 12 秒会打盹。\r\n"
    L"热键：Ctrl+Alt+F 摸头，Ctrl+Alt+P 暂停/恢复。右键托盘图标可打开菜单。\r\n"
    L"本地 API 默认端口 27531（127.0.0.1），文档见仓库 docs/API_MCP.md。\r\n";

}  // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int) {
  int argc = 0;
  LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  AppOptions opts;
  bool doRestore = false, doQuit = false, doMcp = false, doHelp = false, doVersion = false, noDialog = false;
  for (int i = 1; i < argc; ++i) {
    std::wstring a = argv[i];
    std::wstring al = a;
    for (auto& c : al) c = static_cast<wchar_t>(towlower(c));
    if (al == L"--no-pointer") {
      opts.noPointer = true;
    } else if (al == L"--headless") {
      opts.headless = true;
    } else if (al == L"--silent") {
      opts.silent = true;
    } else if (al == L"--autostart") {
      // accepted for the autostart registry entry; nothing special to do
    } else if (al == L"--restore") {
      doRestore = true;
    } else if (al == L"--quit") {
      doQuit = true;
    } else if (al == L"--mcp") {
      doMcp = true;
    } else if (al == L"--help" || al == L"-h" || al == L"/?") {
      doHelp = true;
    } else if (al == L"--version") {
      doVersion = true;
    } else if (al == L"--no-dialog") {
      noDialog = true;
    } else if (al == L"--data-dir" && i + 1 < argc) {
      opts.dataDir = Narrow(argv[++i]);
    } else if (al.rfind(L"--data-dir=", 0) == 0) {
      opts.dataDir = Narrow(a.substr(11));
    }
  }
  if (argv) LocalFree(argv);
  g_noDialog = noDialog;

  if (doHelp) {
    PrintToConsole(kHelpText);
    return 0;
  }
  if (doVersion) {
    PrintToConsole(L"Forepaw 1.0.0 (Windows x64, MIT License)\n");
    return 0;
  }
  if (doRestore) {
    RestoreSystemCursorsDefaults();
    PrintToConsole(L"System cursors restored to the Windows default scheme.\n");
    return 0;
  }
  if (doQuit) {
    const int port = DiscoverServerPort();
    if (port <= 0) {
      PrintToConsole(L"Forepaw is not running.\n");
      return 1;
    }
    HttpResult r = HttpLocalRequest(port, "POST", "/v1/action", "{\"action\":\"quit\"}");
    PrintToConsole(r.Ok() ? L"Forepaw is shutting down.\n" : L"Failed to contact Forepaw.\n");
    return r.Ok() ? 0 : 1;
  }
  if (doMcp) return RunMcpStdioBridge();

  // One instance per data directory (custom data dirs may run side by side for tests).
  std::wstring mutexName = L"Local\\Forepaw.SingleInstance";
  if (!opts.dataDir.empty()) {
    uint64_t hash = 1469598103934665603ull;
    for (unsigned char c : opts.dataDir) {
      hash ^= c;
      hash *= 1099511628211ull;
    }
    wchar_t buf[32];
    swprintf_s(buf, L".%08X", static_cast<unsigned>(hash & 0xFFFFFFFFu));
    mutexName += buf;
  }
  HANDLE mutex = CreateMutexW(nullptr, TRUE, mutexName.c_str());
  if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
    CloseHandle(mutex);
    if (!opts.silent) {
      MessageBoxW(nullptr,
                  L"Forepaw 已经在运行啦（猫猫在任务栏右下角看着你）。\n\n右键托盘图标可以打开菜单；也可以用 --quit 让它退出。",
                  L"Forepaw · 前前", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
    }
    return 0;
  }

  Gdiplus::GdiplusStartupInput gsi;
  ULONG_PTR token = 0;
  if (Gdiplus::GdiplusStartup(&token, &gsi, nullptr) != Gdiplus::Ok) {
    if (mutex) CloseHandle(mutex);
    return 1;
  }

  int rc = 0;
  {
    App app;
    rc = app.Run(hInst, opts);
  }
  Gdiplus::GdiplusShutdown(token);
  if (mutex) CloseHandle(mutex);
  return rc;
}