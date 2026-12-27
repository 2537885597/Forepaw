#include "cat/poster.h"

#include <cmath>
#include <cstring>
#include <vector>

#include "cat/art.h"
#include "cat/art_internal.h"
#include "core/common.h"

namespace fp {

namespace {

int GetEncoderClsid(const wchar_t* mime, CLSID* clsid) {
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

struct ActionCard {
  const char* zh;
  const char* en;
  const wchar_t* desc;
  Anim anim;
  float t;
  float rollAngle;
  float mouth;
  float pet;
  bool marker;
};

// A tiny standalone yarn ball used only by the preview poster (the app draws its
// yarn ball into a separate layered window via DrawYarn()).
void DrawYarnBall(Gdiplus::Graphics& g, float cx, float cy, float r, float rotDeg) {
  using namespace Gdiplus;
  GraphicsState st = g.Save();
  g.TranslateTransform(cx, cy);
  g.RotateTransform(rotDeg);
  SolidBrush sh(Color(56, 0, 0, 0));
  g.FillEllipse(&sh, -r * 1.05f, r * 0.78f, r * 2.1f, r * 0.5f);
  GraphicsPath ball;
  ball.AddEllipse(-r, -r, r * 2.0f, r * 2.0f);
  PathGradientBrush br(&ball);
  br.SetCenterPoint(PointF(-r * 0.32f, -r * 0.36f));
  br.SetCenterColor(Color(255, 255, 226, 142));
  int n = ball.GetPointCount();
  std::vector<Color> cols(static_cast<size_t>(n), Color(255, 208, 138, 42));
  br.SetSurroundColors(cols.data(), &n);
  g.FillPath(&br, &ball);
  Pen strand(Color(205, 176, 110, 28), r * 0.115f);
  strand.SetStartCap(LineCapRound);
  strand.SetEndCap(LineCapRound);
  g.DrawBezier(&strand, -r * 0.83f, -r * 0.27f, -r * 0.4f, -r * 0.73f, r * 0.33f, -r * 0.8f, r * 0.8f, -r * 0.33f);
  g.DrawBezier(&strand, -r * 0.9f, r * 0.2f, -r * 0.33f, -r * 0.2f, r * 0.47f, r * 0.07f, r * 0.83f, r * 0.53f);
  g.DrawBezier(&strand, -r * 0.53f, r * 0.73f, 0.0f, r * 0.27f, r * 0.4f, r * 0.4f, r * 0.6f, r * 0.8f);
  Pen loose(Color(235, 208, 138, 42), r * 0.13f);
  loose.SetStartCap(LineCapRound);
  loose.SetEndCap(LineCapRound);
  g.DrawBezier(&loose, r * 0.78f, r * 0.5f, r * 1.05f, r * 0.8f, r * 1.12f, r * 0.45f, r * 1.34f, r * 0.6f);
  g.Restore(st);
}

std::vector<std::wstring> WrapLines(Gdiplus::Graphics& g, const std::wstring& text, float em, float maxW) {
  using namespace fp::art;
  std::vector<std::wstring> lines;
  std::wstring cur;
  for (wchar_t ch : text) {
    std::wstring test = cur + ch;
    if (!cur.empty() && MeasureTextW(g, test, em, false, L"Microsoft YaHei UI") > maxW) {
      lines.push_back(cur);
      cur.clear();
      cur += ch;
    } else {
      cur = test;
    }
  }
  if (!cur.empty()) lines.push_back(cur);
  return lines;
}

}  // namespace

bool SaveBitmapPng(Gdiplus::Bitmap& bmp, const std::string& path) {
  CLSID clsid;
  if (GetEncoderClsid(L"image/png", &clsid) < 0) return false;
  std::wstring wpath = Widen(path);
  return bmp.Save(wpath.c_str(), &clsid, nullptr) == Gdiplus::Ok;
}

bool RenderPreviewPng(const std::string& outPath, const std::vector<Skin>& skins, std::string& err) {
  using namespace Gdiplus;
  using namespace fp::art;
  const int W = 1560, H = 1220;
  Bitmap bmp(W, H, PixelFormat32bppPARGB);
  Graphics g(&bmp);
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
  g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  g.Clear(Col(0xFFF7F1E6));

  const Skin* hero = &skins.front();
  for (const auto& s : skins) {
    if (s.id == "qianqian") {
      hero = &s;
      break;
    }
  }

  // Header
  DrawTextL(g, L"Forepaw · 前前", 62.0f, 62.0f, 46.0f, 0xFF262530, 0, true);
  DrawTextL(g, L"开源猫猫鼠标 —— 跟着你跑、挥爪、推毛线球、翻滚、打盹、喵一声", 66.0f, 108.0f, 19.0f, 0xFF6F6A63, 0, false);
  DrawTextL(g, L"github.com/2537885597/Forepaw", 1498.0f, 70.0f, 18.0f, 0xFF9A938A, 2, true);

  const ActionCard actions[] = {
      {"坐下", "Sit", L"指针停下，它就乖乖坐好。", Anim::Sit, 0.9f, 0.0f, 0.0f, 0.0f, true},
      {"散步", "Walk", L"指针一动，迈着小碎步跟上来。", Anim::Walk, 0.16f, 0.0f, 0.0f, 0.0f, false},
      {"奔跑", "Run", L"离得远了，撒开小短腿狂奔。", Anim::Run, 0.11f, 0.0f, 0.0f, 0.0f, false},
      {"挥爪", "Swat", L"每一次点击，都伸爪拍一下。", Anim::Swat, 0.072f, 0.0f, 0.0f, 0.0f, true},
      {"推毛线", "Drag", L"按住拖动，推着毛线球小跑。", Anim::Drag, 0.13f, 0.0f, 0.0f, 0.0f, false},
      {"翻滚", "Roll", L"快速晃两下鼠标，原地滚一圈。", Anim::Roll, 0.30f, 1.1f, 0.0f, 0.0f, false},
      {"打盹", "Sleep", L"静置一会儿就蜷成一团睡着。", Anim::Sleep, 0.9f, 0.0f, 0.0f, 0.0f, false},
      {"摸头", "Pet", L"按 Ctrl+Alt+F 蹭蹭你的手。", Anim::Pet, 0.36f, 0.0f, 0.0f, 1.0f, false},
      {"喵叫", "Meow", L"滚轮一响，奶声奶气喵一句。", Anim::Meow, 0.20f, 0.0f, 0.9f, 0.0f, false},
  };

  const float cellW = 460.0f, cellH = 264.0f, gap = 10.0f;
  const float gridX = 80.0f, gridY = 146.0f;
  const float k = 0.92f;
  for (int i = 0; i < 9; ++i) {
    float x = gridX + (i % 3) * (cellW + gap);
    float y = gridY + (i / 3) * (cellH + gap);
    GraphicsPath card;
    MakeRoundedRect(card, x, y, cellW, cellH, 20.0f);
    SolidBrush white(Col(0xFFFFFFFF));
    g.FillPath(&white, &card);
    Pen border(Col(0xFFE9E0D2), 1.4f);
    g.DrawPath(&border, &card);

    // scene
    GraphicsState cellState = g.Save();
    g.SetClip(&card, CombineModeReplace);
    g.TranslateTransform(x + 8.0f, y + 8.0f);
    g.ScaleTransform(k, k);
    Pose p;
    p.anim = actions[i].anim;
    p.t = actions[i].t;
    p.rollAngle = actions[i].rollAngle;
    p.mouth = actions[i].mouth;
    p.petWiggle = actions[i].pet;
    p.facing = 1;
    p.breath = 0.35f;
    if (p.anim == Anim::Sit) {
      p.gazeX = 0.55f;
      p.gazeY = -0.1f;
    }
    if (p.anim == Anim::Swat) p.swatPaw = 1;
    FxView fx;
    fx.showMarker = actions[i].marker;
    fx.markerAlpha = 0.95f;
    if (p.anim == Anim::Swat) fx.ringT = 0.42f;
    if (p.anim == Anim::Meow) fx.noteT = 0.3f;
    if (p.anim == Anim::Pet) {
      HeartFx h1{-34.0f, -130.0f, 0.36f, 1.3f, 1.05f};
      HeartFx h2{30.0f, -122.0f, 0.22f, 1.3f, 0.85f};
      fx.hearts = {h1, h2};
    }
    DrawScene(g, p, *hero, fx);
    if (p.anim == Anim::Drag) {
      DrawYarnBall(g, 160.0f + 27.0f, 216.0f - 15.0f, 15.5f, 20.0f);
    }
    g.Restore(cellState);

    // labels
    float tx = x + 306.0f;
    DrawTextL(g, Widen(actions[i].zh), tx, y + 86.0f, 26.0f, 0xFF262530, 0, true);
    DrawTextL(g, Widen(std::string(" ") + actions[i].en), tx + MeasureTextW(g, Widen(actions[i].zh), 26.0f, true, L"Microsoft YaHei UI") + 12.0f,
              y + 90.0f, 15.0f, 0xFFA39A8E, 0, true);
    std::vector<std::wstring> lines = WrapLines(g, actions[i].desc, 14.5f, 140.0f);
    for (size_t li = 0; li < lines.size() && li < 2; ++li) {
      DrawTextL(g, lines[li], tx, y + 136.0f + static_cast<float>(li) * 24.0f, 14.5f, 0xFF77716A, 0, false);
    }
  }

  // Skins row
  const float rowY = 1012.0f;
  DrawTextL(g, L"内置皮肤 · Built-in skins", 82.0f, rowY - 32.0f, 17.0f, 0xFF6F6A63, 0, true);
  int shown = 0;
  const float skinW = 226.0f, skinH = 176.0f, skinGap = 9.0f;
  for (const auto& s : skins) {
    if (shown >= 6) break;
    float x = 80.0f + shown * (skinW + skinGap);
    float y = rowY;
    GraphicsPath card;
    MakeRoundedRect(card, x, y, skinW, skinH, 18.0f);
    SolidBrush white(Col(0xFFFFFFFF));
    g.FillPath(&white, &card);
    Pen border(Col(0xFFE9E0D2), 1.3f);
    g.DrawPath(&border, &card);
    GraphicsState skinState = g.Save();
    g.SetClip(&card, CombineModeReplace);
    const float ks = 0.56f;
    g.TranslateTransform(x + 22.0f, y + 10.0f);
    g.ScaleTransform(ks, ks);
    Pose p;
    p.anim = Anim::Sit;
    p.t = 1.1f;
    p.breath = 0.25f;
    p.gazeX = 0.3f;
    p.gazeY = -0.15f;
    FxView fx;
    DrawScene(g, p, s, fx);
    g.Restore(skinState);
    DrawTextL(g, Widen(s.name), x + 116.0f, y + 146.0f, 15.0f, 0xFF3A3632, 1, true);
    ++shown;
  }

  if (!SaveBitmapPng(bmp, outPath)) {
    err = "failed to save png: " + outPath;
    return false;
  }
  return true;
}

}  // namespace fp