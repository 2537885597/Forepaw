#include "platform/pointer.h"

#include <cstring>

namespace fp {

namespace {

const DWORD kCursorIds[] = {
    OCR_NORMAL, OCR_IBEAM, OCR_HAND, OCR_SIZEALL, OCR_SIZENS, OCR_SIZEWE, OCR_UP, OCR_CROSS,
};

HCURSOR BuildColorCursor(const void* pixels, int w, int h, int hotX, int hotY) {
  if (!pixels || w <= 0 || h <= 0 || w > 512 || h > 512) return nullptr;
  const int stride = w * 4;
  BITMAPINFO bi{};
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = w;
  bi.bmiHeader.biHeight = -h;
  bi.bmiHeader.biPlanes = 1;
  bi.bmiHeader.biBitCount = 32;
  bi.bmiHeader.biCompression = BI_RGB;
  void* dst = nullptr;
  HDC screen = GetDC(nullptr);
  HBITMAP color = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &dst, nullptr, 0);
  ReleaseDC(nullptr, screen);
  if (!color || !dst) {
    if (color) DeleteObject(color);
    return nullptr;
  }
  std::memcpy(dst, pixels, static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);

  // AND mask: 1 = transparent (alpha == 0), 0 = opaque.
  const int maskStride = ((w + 31) / 32) * 4;
  std::vector<BYTE> maskBits(static_cast<size_t>(maskStride) * static_cast<size_t>(h), 0);
  const BYTE* src = static_cast<const BYTE*>(pixels);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const BYTE a = src[static_cast<size_t>(y) * stride + static_cast<size_t>(x) * 4u + 3u];
      if (a < 8) maskBits[static_cast<size_t>(y) * maskStride + static_cast<size_t>(x / 8)] |=
          static_cast<BYTE>(0x80u >> (x % 8));
    }
  }
  HBITMAP mask = CreateBitmap(w, h, 1, 1, maskBits.data());
  if (!mask) {
    DeleteObject(color);
    return nullptr;
  }

  ICONINFO ii{};
  ii.fIcon = FALSE;
  ii.xHotspot = static_cast<DWORD>(hotX);
  ii.yHotspot = static_cast<DWORD>(hotY);
  ii.hbmMask = mask;
  ii.hbmColor = color;
  HCURSOR cur = CreateIconIndirect(&ii);
  DeleteObject(mask);
  DeleteObject(color);
  return cur;
}

}  // namespace

void RestoreSystemCursorsDefaults() {
  SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, SPIF_SENDCHANGE);
}

PointerManager::~PointerManager() {
  Restore();
  for (auto& s : saved_) {
    if (s.handle) DestroyIcon(s.handle);
  }
  saved_.clear();
}

bool PointerManager::Init() {
  if (inited_) return true;
  for (DWORD id : kCursorIds) {
    HCURSOR cur = LoadCursorW(nullptr, MAKEINTRESOURCEW(id));
    HCURSOR copy = cur ? CopyIcon(cur) : nullptr;
    if (copy) saved_.push_back({id, copy});
  }
  inited_ = !saved_.empty();
  return inited_;
}

bool PointerManager::ApplyFromSurface(const void* pixels, int w, int h, int hotX, int hotY) {
  if (!Init()) return false;
  HCURSOR cur = BuildColorCursor(pixels, w, h, hotX, hotY);
  if (!cur) return false;
  bool any = false;
  for (const auto& s : saved_) {
    HCURSOR copy = CopyIcon(cur);
    if (copy) {
      if (SetSystemCursor(copy, s.id)) any = true;
    }
  }
  DestroyIcon(cur);
  if (any) replaced_ = true;
  return any;
}

void PointerManager::Restore() {
  if (!inited_) return;
  bool restored = false;
  for (const auto& s : saved_) {
    HCURSOR copy = CopyIcon(s.handle);
    if (copy) {
      if (SetSystemCursor(copy, s.id)) restored = true;
    }
  }
  if (!restored) RestoreSystemCursorsDefaults();
  replaced_ = false;
}

}  // namespace fp