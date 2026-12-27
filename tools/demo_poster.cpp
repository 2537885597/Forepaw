// Temporary development harness: renders the showcase poster to a PNG file.
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <cstdio>
#include <string>

#include "cat/poster.h"
#include "cat/skin.h"

int main(int argc, char** argv) {
  Gdiplus::GdiplusStartupInput input;
  ULONG_PTR token = 0;
  Gdiplus::GdiplusStartup(&token, &input, nullptr);
  auto skins = fp::BuiltinSkins();
  std::string out = argc > 1 ? argv[1] : "preview.png";
  std::string err;
  bool ok = fp::RenderPreviewPng(out, skins, err);
  printf("ok=%d err=%s\n", ok ? 1 : 0, err.c_str());
  Gdiplus::GdiplusShutdown(token);
  return ok ? 0 : 1;
}