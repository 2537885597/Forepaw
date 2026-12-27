#pragma once

#include <string>
#include <vector>

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include "cat/skin.h"

namespace fp {

bool SaveBitmapPng(Gdiplus::Bitmap& bmp, const std::string& path);

// Renders the showcase poster (all actions + all skins) to a PNG file.
bool RenderPreviewPng(const std::string& outPath, const std::vector<Skin>& skins, std::string& err);

}  // namespace fp