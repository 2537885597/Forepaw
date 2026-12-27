#pragma once

// Shared drawing helpers for the Forepaw procedural cat renderer.
// All coordinates are in "design units" (see art.h).

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "cat/art.h"
#include "cat/skin.h"

namespace fp {
namespace art {

using Gdiplus::Bitmap;
using Gdiplus::Brush;
using Gdiplus::Color;
using Gdiplus::CombineModeReplace;
using Gdiplus::Font;
using Gdiplus::FontFamily;
using Gdiplus::FontStyle;
using Gdiplus::FontStyleBold;
using Gdiplus::FontStyleRegular;
using Gdiplus::Graphics;
using Gdiplus::GraphicsPath;
using Gdiplus::GraphicsState;
using Gdiplus::LineCapRound;
using Gdiplus::LineJoinRound;
using Gdiplus::LinearGradientBrush;
using Gdiplus::MatrixOrderAppend;
using Gdiplus::PathGradientBrush;
using Gdiplus::Pen;
using Gdiplus::PointF;
using Gdiplus::RectF;
using Gdiplus::SolidBrush;
using Gdiplus::StringAlignmentCenter;
using Gdiplus::StringFormat;
using Gdiplus::UnitPixel;

constexpr float kPi = 3.14159265358979323846f;

inline Color Col(uint32_t argb) {
  return Color(static_cast<Gdiplus::ARGB>(argb));
}

inline uint32_t WithA(uint32_t c, int alpha) {
  if (alpha < 0) alpha = 0;
  if (alpha > 255) alpha = 255;
  return (c & 0x00FFFFFFu) | (static_cast<uint32_t>(alpha) << 24);
}

inline uint32_t Fade(uint32_t c, float f) {
  int a = static_cast<int>(((c >> 24) & 0xFF) * std::clamp(f, 0.0f, 1.0f));
  return (c & 0x00FFFFFFu) | (static_cast<uint32_t>(a) << 24);
}

inline uint32_t Mix(uint32_t a, uint32_t b, float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  auto ch = [&](int shift) {
    float x = static_cast<float>((a >> shift) & 0xFF);
    float y = static_cast<float>((b >> shift) & 0xFF);
    return static_cast<uint32_t>(x + (y - x) * t + 0.5f) & 0xFF;
  };
  return (a & 0xFF000000u) | (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

inline uint32_t Lighten(uint32_t c, float t) { return Mix(c, 0xFFFFFFFFu, t); }
inline uint32_t Darken(uint32_t c, float t) { return Mix(c, 0xFF000000u, t); }

inline float Lum(uint32_t c) {
  float r = static_cast<float>((c >> 16) & 0xFF);
  float g = static_cast<float>((c >> 8) & 0xFF);
  float b = static_cast<float>(c & 0xFF);
  return (0.299f * r + 0.587f * g + 0.114f * b) / 255.0f;
}

inline float Clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }
inline float Smooth(float a, float b, float x) {
  float t = Clamp01((x - a) / (b - a));
  return t * t * (3.0f - 2.0f * t);
}
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }

// Soft two-color radial fill: light in the middle, base colour around the edge.
inline void FillSoft(Graphics& g, GraphicsPath& path, float cx, float cy, uint32_t inner, uint32_t outer) {
  if (path.GetPointCount() == 0) return;
  PathGradientBrush br(&path);
  br.SetCenterPoint(PointF(cx, cy));
  br.SetCenterColor(Col(inner));
  int n = path.GetPointCount();
  std::vector<Color> cols(static_cast<size_t>(n), Col(outer));
  br.SetSurroundColors(cols.data(), &n);
  g.FillPath(&br, &path);
}

inline void RoundCap(Pen& pen) {
  pen.SetStartCap(LineCapRound);
  pen.SetEndCap(LineCapRound);
  pen.SetLineJoin(LineJoinRound);
}

inline void FillCircle(Graphics& g, float cx, float cy, float r, uint32_t color) {
  SolidBrush b(Col(color));
  g.FillEllipse(&b, cx - r, cy - r, r * 2, r * 2);
}

inline void FillEllipse(Graphics& g, float cx, float cy, float rx, float ry, uint32_t color) {
  SolidBrush b(Col(color));
  g.FillEllipse(&b, cx - rx, cy - ry, rx * 2, ry * 2);
}

inline void MakeRoundedRect(GraphicsPath& p, float x, float y, float w, float h, float r) {
  p.AddArc(x, y, r * 2, r * 2, 180, 90);
  p.AddArc(x + w - r * 2, y, r * 2, r * 2, 270, 90);
  p.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0, 90);
  p.AddArc(x, y + h - r * 2, r * 2, r * 2, 90, 90);
  p.CloseFigure();
}

inline void MakeHeart(GraphicsPath& h, float cx, float cy, float r) {
  h.AddBezier(cx, cy + r * 0.95f, cx - r * 1.6f, cy - r * 0.15f, cx - r * 0.8f, cy - r * 1.3f, cx, cy - r * 0.35f);
  h.AddBezier(cx, cy - r * 0.35f, cx + r * 0.8f, cy - r * 1.3f, cx + r * 1.6f, cy - r * 0.15f, cx, cy + r * 0.95f);
  h.CloseFigure();
}

inline float MeasureTextW(Graphics& g, const std::wstring& text, float em, bool bold, const wchar_t* family) {
  if (text.empty()) return 0.0f;
  FontFamily fam(family);
  FontFamily fallback(L"Segoe UI");
  const FontFamily* pf = (fam.GetLastStatus() == Gdiplus::Ok) ? &fam : &fallback;
  Font font(pf, em, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
  RectF layout(0, 0, 2000, 400);
  RectF bounds;
  StringFormat fmt;
  fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
  g.MeasureString(text.c_str(), static_cast<INT>(text.size()), &font, layout, &fmt, &bounds);
  return bounds.Width;
}

inline void DrawTextL(Graphics& g, const std::wstring& text, float x, float y, float em, uint32_t color, int align,
                      bool bold, const wchar_t* family = L"Microsoft YaHei UI") {
  if (text.empty()) return;
  FontFamily fam(family);
  FontFamily fallback(L"Segoe UI");
  const FontFamily* pf = (fam.GetLastStatus() == Gdiplus::Ok) ? &fam : &fallback;
  Font font(pf, em, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
  SolidBrush brush(Col(color));
  StringFormat fmt;
  fmt.SetAlignment(align == 1 ? StringAlignmentCenter : (align == 2 ? Gdiplus::StringAlignmentFar : Gdiplus::StringAlignmentNear));
  fmt.SetLineAlignment(StringAlignmentCenter);
  fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
  const float left = x - (align == 1 ? 800.0f : (align == 2 ? 1600.0f : 0.0f));
  RectF layout(left, y - 200.0f, 1600.0f, 400.0f);
  g.DrawString(text.c_str(), static_cast<INT>(text.size()), &font, layout, &fmt, &brush);
}

inline void DrawTextC(Graphics& g, const std::wstring& text, float cx, float cy, float em, uint32_t color,
                      bool bold = false, const wchar_t* family = L"Microsoft YaHei UI") {
  DrawTextL(g, text, cx, cy, em, color, 1, bold, family);
}

// Shared pieces also used from art_side.cpp.
void DrawBellShape(Graphics& g, float x, float y, float r, const Skin& s);
void DrawBowShape(Graphics& g, float x, float y, float r, const Skin& s);
void DrawFlowerShape(Graphics& g, float x, float y, float r, const Skin& s);
void DrawAccessory(Graphics& g, float x, float y, float r, const Skin& s);
void DrawSwatArm(Graphics& g, float side, float reach, const Skin& s);

// Side view helper: mode 0 = walk, 1 = run, 2 = knead/drag.
void DrawSide(Graphics& g, const Pose& p, const Skin& s, int mode);

}  // namespace art
}  // namespace fp