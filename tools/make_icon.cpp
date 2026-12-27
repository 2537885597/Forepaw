// Generates assets/app.ico from the procedural cat renderer (DrawIcon).
// Usage: make_icon.exe <out.ico>

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <cstdio>
#include <string>
#include <vector>

#include "cat/art.h"
#include "cat/skin.h"
#include "core/common.h"

using namespace fp;

static int GetEncoderClsid(const wchar_t* mime, CLSID* clsid) {
  UINT num = 0, size = 0;
  Gdiplus::GetImageEncodersSize(&num, &size);
  if (size == 0) return -1;
  std::vector<BYTE> buf(size);
  auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
  Gdiplus::GetImageEncoders(num, size, info);
  for (UINT i = 0; i < num; ++i) {
    if (wcscmp(info[i].MimeType, mime) == 0) {
      *clsid = info[i].Clsid;
      return static_cast<int>(i);
    }
  }
  return -1;
}

static bool BitmapToPngBytes(Gdiplus::Bitmap& bmp, std::string& out) {
  CLSID clsid;
  if (GetEncoderClsid(L"image/png", &clsid) < 0) return false;
  IStream* stream = nullptr;
  if (CreateStreamOnHGlobal(nullptr, TRUE, &stream) != S_OK) return false;
  if (bmp.Save(stream, &clsid, nullptr) != Gdiplus::Ok) {
    stream->Release();
    return false;
  }
  STATSTG stat{};
  if (stream->Stat(&stat, STATFLAG_NONAME) != S_OK) {
    stream->Release();
    return false;
  }
  HGLOBAL h = nullptr;
  if (GetHGlobalFromStream(stream, &h) != S_OK || !h) {
    stream->Release();
    return false;
  }
  void* data = GlobalLock(h);
  if (!data) {
    stream->Release();
    return false;
  }
  out.assign(static_cast<const char*>(data), static_cast<size_t>(stat.cbSize.QuadPart));
  GlobalUnlock(h);
  stream->Release();
  return true;
}

static void PutU16(std::string& s, uint16_t v) {
  s.push_back(static_cast<char>(v & 0xFF));
  s.push_back(static_cast<char>((v >> 8) & 0xFF));
}

static void PutU32(std::string& s, uint32_t v) {
  s.push_back(static_cast<char>(v & 0xFF));
  s.push_back(static_cast<char>((v >> 8) & 0xFF));
  s.push_back(static_cast<char>((v >> 16) & 0xFF));
  s.push_back(static_cast<char>((v >> 24) & 0xFF));
}

int main(int argc, char** argv) {
  const std::string outPath = argc > 1 ? argv[1] : "assets/app.ico";
  Gdiplus::GdiplusStartupInput gsi;
  ULONG_PTR token = 0;
  if (Gdiplus::GdiplusStartup(&token, &gsi, nullptr) != Gdiplus::Ok) {
    std::fprintf(stderr, "gdiplus startup failed\n");
    return 1;
  }

  const Skin skin = *FindBuiltin("qianqian");
  const int sizes[] = {16, 24, 32, 48, 64, 128, 256};
  struct Entry {
    int size;
    std::string png;
  };
  std::vector<Entry> entries;
  for (int sz : sizes) {
    Gdiplus::Bitmap bmp(sz, sz, PixelFormat32bppPARGB);
    if (bmp.GetLastStatus() != Gdiplus::Ok) {
      std::fprintf(stderr, "bitmap failed at %d\n", sz);
      Gdiplus::GdiplusShutdown(token);
      return 2;
    }
    Gdiplus::Graphics g(&bmp);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));
    g.Flush();
    DrawIcon(bmp, skin);
    std::string png;
    if (!BitmapToPngBytes(bmp, png)) {
      std::fprintf(stderr, "png encode failed at %d\n", sz);
      Gdiplus::GdiplusShutdown(token);
      return 3;
    }
    entries.push_back({sz, png});
  }

  std::string ico;
  PutU16(ico, 0);  // reserved
  PutU16(ico, 1);  // type icon
  PutU16(ico, static_cast<uint16_t>(entries.size()));
  uint32_t offset = 6 + 16 * static_cast<uint32_t>(entries.size());
  for (const auto& e : entries) {
    ico.push_back(static_cast<char>(e.size >= 256 ? 0 : e.size));
    ico.push_back(static_cast<char>(e.size >= 256 ? 0 : e.size));
    ico.push_back(0);  // palette
    ico.push_back(0);  // reserved
    PutU16(ico, 1);    // planes
    PutU16(ico, 32);   // bpp
    PutU32(ico, static_cast<uint32_t>(e.png.size()));
    PutU32(ico, offset);
    offset += static_cast<uint32_t>(e.png.size());
  }
  for (const auto& e : entries) ico += e.png;

  if (!WriteFileBytes(outPath, ico)) {
    std::fprintf(stderr, "cannot write %s\n", outPath.c_str());
    Gdiplus::GdiplusShutdown(token);
    return 4;
  }
  Gdiplus::GdiplusShutdown(token);
  std::printf("ok ico=%s entries=%zu bytes=%zu\n", outPath.c_str(), entries.size(), ico.size());
  return 0;
}