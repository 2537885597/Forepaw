#include "cat/art_internal.h"

#include <cmath>

namespace fp {
namespace art {

namespace {

void DrawSideLeg(Graphics& g, float topX, float topY, float footX, float footY, uint32_t color, float width,
                 float pawRx, float pawRy, uint32_t pawColor) {
  Pen leg(Col(color), width);
  RoundCap(leg);
  g.DrawLine(&leg, topX, topY, footX, footY);
  FillEllipse(g, footX, footY, pawRx, pawRy, pawColor);
}

}  // namespace

// Side-view cat facing right. mode: 0 walk, 1 run, 2 knead / drag yarn.
void DrawSide(Graphics& g, const Pose& p, const Skin& s, int mode) {
  const bool dark = Lum(s.fur) < 0.5f;
  const uint32_t lineColor = dark ? Lighten(s.furLight, 0.32f) : Darken(s.fur, 0.25f);
  const bool socks = (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor);
  const bool point = (s.pattern == Pattern::Point);
  const uint32_t pawColor = (socks || point) ? s.accent : s.fur;

  float cycle, stride, lift;
  if (mode == 0) {
    cycle = 0.56f;
    stride = 11.0f;
    lift = 8.0f;
  } else if (mode == 1) {
    cycle = 0.34f;
    stride = 22.0f;
    lift = 12.0f;
  } else {
    cycle = 0.46f;
    stride = 5.0f;
    lift = 8.0f;
  }
  float ph = fmodf(p.t, cycle) / cycle;
  float bob = 0.0f;
  if (mode == 0) bob = sinf(ph * 4.0f * kPi) * 1.2f;
  else if (mode == 1) bob = sinf(ph * 4.0f * kPi) * 3.2f;
  else bob = sinf(ph * 4.0f * kPi) * 1.0f;

  if (mode == 2) g.TranslateTransform(-42.0f, 0.0f);  // front paws reach the yarn at the anchor

  FillEllipse(g, -4.0f, 1.5f, 48.0f, 7.4f, 0x2C000000);

  if (mode == 1) {
    Pen sl(Col(0x66FFFFFF), 2.2f);
    RoundCap(sl);
    g.DrawLine(&sl, -90.0f, -62.0f, -70.0f, -62.0f);
    g.DrawLine(&sl, -96.0f, -40.0f, -74.0f, -40.0f);
    g.DrawLine(&sl, -86.0f, -22.0f, -70.0f, -22.0f);
    int da = static_cast<int>((1.0f - ph) * 85);
    FillCircle(g, -58.0f - 14.0f * ph, -4.0f - 4.0f * ph, 5.0f + 3.0f * ph, WithA(0xFFFFFF, da));
    FillCircle(g, -66.0f - 10.0f * ph, -8.0f - 2.0f * ph, 3.5f + 2.0f * ph, WithA(0xFFFFFF, da / 2));
  }

  float bodyY = bob + (mode == 1 ? 2.0f : 0.0f);
  float bodyCenterX = -8.0f;
  float bodyCenterY = -45.0f + bodyY;

  // tail
  {
    uint32_t tc = (point ? s.accent : s.fur);
    Pen pen(Col(tc), 11.5f);
    RoundCap(pen);
    if (mode == 1) {
      float wob = sinf(p.t * 14.0f) * 4.0f;
      g.DrawBezier(&pen, -44.0f, -50.0f + bodyY, -64.0f, -46.0f + bodyY, -84.0f, -52.0f + wob, -98.0f, -44.0f + wob);
    } else {
      float sway = (mode == 2) ? sinf(p.t * 7.0f) * 6.0f : sinf(p.t * 3.0f + ph * 2.0f) * 5.0f;
      float tipY = (mode == 2) ? -90.0f : -84.0f;
      g.DrawBezier(&pen, -45.0f, -52.0f + bodyY, -65.0f, -50.0f + bodyY, -74.0f + sway, -66.0f + bodyY,
                   -64.0f + sway, tipY + bodyY);
    }
  }

  // leg phase offsets
  float phNF, phFF, phNH, phFH;
  if (mode == 1) {
    phNF = ph;
    phFF = ph + 0.12f;
    phNH = ph + 0.5f;
    phFH = ph + 0.55f;
  } else if (mode == 0) {
    phNF = ph;
    phFF = ph + 0.5f;
    phNH = ph + 0.5f;
    phFH = ph;
  } else {
    phNF = ph;
    phFF = ph + 0.5f;
    phNH = 0.0f;
    phFH = 0.0f;
  }
  auto legDx = [](float phl, float strideV) { return strideV * cosf(2.0f * kPi * phl); };
  auto legLift = [](float phl, float liftV) { return liftV * std::max(0.0f, sinf(2.0f * kPi * phl)); };

  // far legs (behind body)
  {
    uint32_t farColor = Darken(s.fur, 0.18f);
    uint32_t farPaw = socks ? Darken(s.accent, 0.12f) : (point ? Darken(s.accent, 0.1f) : farColor);
    float fxFar = 18.0f + legDx(phFF, stride);
    float flFar = legLift(phFF, lift);
    DrawSideLeg(g, 18.0f, -32.0f + bodyY, fxFar, -8.0f - flFar, farColor, 11.5f, 7.6f, 5.4f, farPaw);
    float hxFar = -26.0f + legDx(phFH, stride);
    float hlFar = legLift(phFH, lift);
    DrawSideLeg(g, -26.0f, -32.0f + bodyY, hxFar, -8.0f - hlFar, farColor, 12.5f, 8.2f, 5.8f, farPaw);
  }

  // body
  {
    GraphicsPath body;
    float by = bodyY;
    if (mode == 1) {
      body.AddBezier(-50.0f, -50.0f + by, -30.0f, -64.0f + by, 8.0f, -64.0f + by, 30.0f, -56.0f + by);
      body.AddBezier(30.0f, -56.0f + by, 38.0f, -46.0f + by, 36.0f, -30.0f + by, 28.0f, -24.0f + by);
      body.AddBezier(28.0f, -24.0f + by, 6.0f, -18.0f + by, -28.0f, -20.0f + by, -48.0f, -32.0f + by);
      body.AddBezier(-48.0f, -32.0f + by, -54.0f, -40.0f + by, -52.0f, -46.0f + by, -50.0f, -50.0f + by);
    } else {
      body.AddBezier(-44.0f, -52.0f + by, -20.0f, -66.0f + by, 8.0f, -66.0f + by, 26.0f, -58.0f + by);
      body.AddBezier(26.0f, -58.0f + by, 36.0f, -48.0f + by, 34.0f, -32.0f + by, 28.0f, -26.0f + by);
      body.AddBezier(28.0f, -26.0f + by, 6.0f, -20.0f + by, -30.0f, -22.0f + by, -46.0f, -34.0f + by);
      body.AddBezier(-46.0f, -34.0f + by, -50.0f, -42.0f + by, -48.0f, -48.0f + by, -44.0f, -52.0f + by);
    }
    body.CloseFigure();
    FillSoft(g, body, bodyCenterX - 2.0f, bodyCenterY - 4.0f, s.furLight, s.fur);

    g.SetClip(&body, CombineModeReplace);
    FillEllipse(g, -6.0f, -22.0f + bodyY, 40.0f, 7.0f, WithA(s.furDark, 105));
    if (socks) {
      FillEllipse(g, 4.0f, -30.0f + bodyY, 30.0f, 12.0f, s.accent);
      FillEllipse(g, 28.0f, -44.0f + bodyY, 11.0f, 15.0f, s.accent);
    } else if (s.pattern == Pattern::Calico) {
      FillEllipse(g, -24.0f, -50.0f + bodyY, 17.0f, 14.0f, s.accent);
      FillEllipse(g, 8.0f, -54.0f + bodyY, 15.0f, 12.0f, s.accent2);
      FillEllipse(g, -8.0f, -32.0f + bodyY, 12.0f, 10.0f, s.accent2);
    } else if (s.pattern == Pattern::Tabby) {
      Pen st(Col(Fade(s.accent, 0.85f)), 3.8f);
      RoundCap(st);
      g.DrawBezier(&st, -26.0f, -60.0f + bodyY, -22.0f, -52.0f + bodyY, -20.0f, -48.0f + bodyY, -16.0f, -40.0f + bodyY);
      g.DrawBezier(&st, -8.0f, -63.0f + bodyY, -5.0f, -54.0f + bodyY, -3.0f, -50.0f + bodyY, 0.0f, -42.0f + bodyY);
      g.DrawBezier(&st, 10.0f, -63.0f + bodyY, 12.0f, -55.0f + bodyY, 14.0f, -50.0f + bodyY, 16.0f, -44.0f + bodyY);
    }
    g.ResetClip();
  }

  // near legs
  {
    float nx = 24.0f + legDx(phNF, stride);
    float nl = legLift(phNF, lift);
    DrawSideLeg(g, 24.0f, -34.0f + bodyY, nx, -8.0f - nl, s.fur, 13.0f, 8.6f, 6.0f, pawColor);
    float hx = -32.0f + legDx(phNH, stride);
    float hl = legLift(phNH, lift);
    DrawSideLeg(g, -32.0f, -34.0f + bodyY, hx, -8.0f - hl, s.fur, 14.0f, 9.4f, 6.4f, pawColor);
  }

  // collar
  {
    GraphicsPath col;
    col.AddBezier(8.0f, -66.0f + bodyY, 14.0f, -58.0f + bodyY, 22.0f, -54.0f + bodyY, 30.0f, -56.0f + bodyY);
    Pen pen(Col(s.collar), 6.6f);
    RoundCap(pen);
    g.DrawPath(&pen, &col);
    if (s.accessory != Accessory::None) DrawAccessory(g, 21.0f, -51.0f + bodyY, 5.6f, s);
  }

  // head
  {
    float hx = 32.0f;
    float hy = (mode == 1 ? -74.0f : (mode == 2 ? -72.0f : -78.0f)) + bodyY;
    GraphicsState headState = g.Save();
    g.TranslateTransform(hx, hy);
    if (mode == 1) g.RotateTransform(4.0f);
    if (mode == 2) g.RotateTransform(7.0f);

    // far ear
    {
      GraphicsPath fe;
      fe.AddBezier(6.0f, -22.0f, 12.0f, -34.0f, 18.0f, -44.0f, 22.0f, -44.0f);
      fe.AddBezier(22.0f, -44.0f, 26.0f, -38.0f, 26.0f, -28.0f, 24.0f, -20.0f);
      fe.CloseFigure();
      SolidBrush eb(Col(point ? Darken(s.accent, 0.12f) : Darken(s.fur, 0.16f)));
      GraphicsState feState = g.Save();
      if (mode == 1) g.RotateTransform(-26.0f);
      g.FillPath(&eb, &fe);
      g.Restore(feState);
    }

    GraphicsPath head;
    head.AddEllipse(-28.0f, -28.0f, 56.0f, 56.0f);
    FillSoft(g, head, -4.0f, -8.0f, s.furLight, s.fur);

    // muzzle + cheek fluff
    {
      SolidBrush mb(Col((socks || point) ? s.accent : s.fur));
      g.FillEllipse(&mb, 14.0f, -8.0f, 24.0f, 20.0f);
      PointF tuft[3] = {PointF(-24.0f, 2.0f), PointF(-36.0f, 6.0f), PointF(-24.0f, 10.0f)};
      SolidBrush tb(Col(s.fur));
      g.FillPolygon(&tb, tuft, 3);
    }

    g.SetClip(&head, CombineModeReplace);
    if (s.pattern == Pattern::Tabby) {
      Pen st(Col(Fade(s.accent, 0.9f)), 3.4f);
      RoundCap(st);
      g.DrawLine(&st, -2.0f, -27.0f, -2.0f, -16.0f);
      g.DrawLine(&st, -12.0f, -25.0f, -10.0f, -16.0f);
      g.DrawLine(&st, 8.0f, -26.0f, 8.0f, -17.0f);
    } else if (s.pattern == Pattern::Calico) {
      FillEllipse(g, -14.0f, -18.0f, 15.0f, 13.0f, s.accent);
      FillEllipse(g, 8.0f, -20.0f, 13.0f, 11.0f, s.accent2);
    } else if (point) {
      FillEllipse(g, 16.0f, 2.0f, 22.0f, 19.0f, s.accent);
    }
    g.ResetClip();

    // near ear
    {
      GraphicsState neState = g.Save();
      float earRot = (mode == 1) ? -30.0f : 0.0f;
      g.TranslateTransform(-8.0f, -22.0f);
      g.RotateTransform(earRot + p.earTwitch * 6.0f);
      g.TranslateTransform(8.0f, 22.0f);
      GraphicsPath ear;
      ear.AddBezier(-16.0f, -16.0f, -16.0f, -30.0f, -10.0f, -42.0f, -4.0f, -42.0f);
      ear.AddBezier(-4.0f, -42.0f, 2.0f, -38.0f, 6.0f, -28.0f, 6.0f, -20.0f);
      ear.CloseFigure();
      SolidBrush eb(Col(point ? s.accent : s.fur));
      g.FillPath(&eb, &ear);
      GraphicsPath inner;
      inner.AddBezier(-10.0f, -22.0f, -10.0f, -31.0f, -7.0f, -37.0f, -4.0f, -37.0f);
      inner.AddBezier(-4.0f, -37.0f, -1.0f, -34.0f, 1.0f, -28.0f, 1.0f, -23.0f);
      inner.CloseFigure();
      SolidBrush ib(Col(s.earInner));
      g.FillPath(&ib, &inner);
      g.Restore(neState);
    }

    // eye
    {
      const float ex = 10.0f, ey = -5.0f;
      const float rx = 7.4f, ry = 9.0f;
      Pen line(Col(lineColor), 2.8f);
      RoundCap(line);
      if (p.eyeMode == 1) {
        g.DrawBezier(&line, ex - 6.5f, ey + 2.0f, ex - 4.0f, ey - 4.5f, ex + 3.0f, ey - 4.5f, ex + 5.5f, ey + 2.0f);
      } else if (p.eyeMode == 2) {
        g.DrawBezier(&line, ex - 6.5f, ey - 1.0f, ex - 4.0f, ey + 4.2f, ex + 3.0f, ey + 4.2f, ex + 5.5f, ey - 1.0f);
      } else {
        float open = 1.0f - Clamp01(p.blink);
        if (open < 0.16f) {
          g.DrawBezier(&line, ex - 6.5f, ey, ex - 2.0f, ey + 1.4f, ex + 2.0f, ey + 1.4f, ex + 5.5f, ey);
        } else {
          float h = ry * open;
          FillEllipse(g, ex, ey, rx, h, s.eyeOuter);
          GraphicsPath iris;
          iris.AddEllipse(ex - rx + 1.3f, ey - h + 1.3f, (rx - 1.3f) * 2.0f, (h - 1.3f) * 2.0f);
          PathGradientBrush ib(&iris);
          ib.SetCenterPoint(PointF(ex + 1.0f, ey + 1.0f));
          ib.SetCenterColor(Col(s.eyeInner));
          int n = iris.GetPointCount();
          std::vector<Color> cols(static_cast<size_t>(n), Col(s.eyeOuter));
          ib.SetSurroundColors(cols.data(), &n);
          g.FillPath(&ib, &iris);
          float gx = std::clamp(p.gazeX, -1.0f, 1.0f) * 2.2f;
          float gy = std::clamp(p.gazeY, -1.0f, 1.0f) * 1.8f + (mode == 2 ? 1.6f : 0.0f);
          FillEllipse(g, ex + 1.6f + gx, ey + gy, 3.6f, 4.4f, 0xFF17130F);
          FillCircle(g, ex - 0.8f + gx, ey - 2.6f + gy, 1.7f, 0xFFFFFFFF);
          FillCircle(g, ex + 3.2f + gx, ey + 2.2f + gy, 0.8f, 0xB8FFFFFF);
        }
      }
    }

    // nose, mouth, whiskers, blush
    {
      PointF nose[3] = {PointF(27.0f, -4.0f), PointF(21.5f, -6.8f), PointF(21.8f, -1.6f)};
      SolidBrush nb(Col(s.nose));
      g.FillPolygon(&nb, nose, 3);
      FillCircle(g, 23.4f, -4.8f, 0.9f, WithA(0xFFFFFF, 150));
      Pen mp(Col(WithA(s.mouth, 230)), 1.7f);
      RoundCap(mp);
      g.DrawBezier(&mp, 22.0f, -1.0f, 21.0f, 2.4f, 17.0f, 3.4f, 14.5f, 1.6f);
      g.DrawBezier(&mp, 22.0f, -1.0f, 22.8f, 2.2f, 26.0f, 2.4f, 27.6f, 0.2f);
      const uint32_t wc = dark ? WithA(0xFFFFFF, 120) : WithA(Darken(s.fur, 0.45f), 120);
      Pen wh(Col(wc), 1.1f);
      RoundCap(wh);
      g.DrawLine(&wh, 23.0f, 1.0f, 42.0f, -4.0f);
      g.DrawLine(&wh, 23.0f, 3.0f, 43.0f, 3.0f);
      g.DrawLine(&wh, 22.0f, 4.5f, 40.0f, 10.0f);
    }
    FillEllipse(g, 2.0f, 5.0f, 5.6f, 3.0f, WithA(s.blush, 60));
    g.Restore(headState);
  }
}

}  // namespace art

// Yarn ball for the separate 96x96-unit effects window (ball centre 48,46).
void DrawYarn(Gdiplus::Graphics& g, float alpha, float rotation) {
  using namespace art;
  GraphicsState yarnState = g.Save();
  g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
  g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
  g.Clear(Col(0x00000000));
  if (alpha <= 0.01f) {
    g.Restore(yarnState);
    return;
  }
  int a = static_cast<int>(255 * alpha);
  FillEllipse(g, 48.0f, 66.0f, 16.0f, 4.0f, WithA(0x000000, static_cast<int>(52 * alpha)));

  g.TranslateTransform(48.0f, 46.0f);
  g.RotateTransform(rotation * 180.0f / kPi);

  GraphicsPath ball;
  ball.AddEllipse(-15.0f, -15.0f, 30.0f, 30.0f);
  PathGradientBrush br(&ball);
  br.SetCenterPoint(PointF(-4.0f, -5.0f));
  br.SetCenterColor(Col(WithA(0xFFE08A, a)));
  int n = ball.GetPointCount();
  std::vector<Color> cols(static_cast<size_t>(n), Col(WithA(0xD28C2A, a)));
  br.SetSurroundColors(cols.data(), &n);
  g.FillPath(&br, &ball);

  Pen strand(Col(WithA(0xB0711E, static_cast<int>(190 * alpha))), 1.7f);
  RoundCap(strand);
  g.DrawBezier(&strand, -12.5f, -4.0f, -6.0f, -11.0f, 5.0f, -12.0f, 12.0f, -5.0f);
  g.DrawBezier(&strand, -13.5f, 3.0f, -5.0f, -3.0f, 7.0f, 1.0f, 12.5f, 8.0f);
  g.DrawBezier(&strand, -8.0f, 11.0f, 0.0f, 4.0f, 6.0f, 6.0f, 9.0f, 12.0f);
  FillEllipse(g, -5.5f, -7.5f, 3.6f, 2.4f, WithA(0xFFFFFF, static_cast<int>(150 * alpha)));
  g.Restore(yarnState);
}

}  // namespace fp