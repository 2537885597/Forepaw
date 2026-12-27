#include "cat/art_internal.h"

#include <cmath>
#include <cstring>
#include <vector>

#include "core/common.h"

namespace fp {

const char* AnimName(Anim a) {
  switch (a) {
    case Anim::Sit: return "sit";
    case Anim::Walk: return "walk";
    case Anim::Run: return "run";
    case Anim::Swat: return "swat";
    case Anim::Drag: return "drag";
    case Anim::Roll: return "roll";
    case Anim::Sleep: return "sleep";
    case Anim::Pet: return "pet";
    case Anim::Meow: return "meow";
    default: return "sit";
  }
}

bool AnimFromName(const std::string& name, Anim& out) {
  std::string n = ToLower(Trim(name));
  if (n == "sit") out = Anim::Sit;
  else if (n == "walk") out = Anim::Walk;
  else if (n == "run") out = Anim::Run;
  else if (n == "swat") out = Anim::Swat;
  else if (n == "drag" || n == "play" || n == "yarn") out = Anim::Drag;
  else if (n == "roll") out = Anim::Roll;
  else if (n == "sleep" || n == "nap") out = Anim::Sleep;
  else if (n == "pet") out = Anim::Pet;
  else if (n == "meow") out = Anim::Meow;
  else return false;
  return true;
}

namespace art {

void DrawBellShape(Graphics& g, float x, float y, float r, const Skin& s) {
  GraphicsPath bp;
  bp.AddEllipse(x - r, y - r, r * 2, r * 2);
  FillSoft(g, bp, x - r * 0.32f, y - r * 0.36f, Lighten(s.bell, 0.6f), s.bell);
  Pen slot(Col(Darken(s.bell, 0.45f)), r * 0.22f);
  RoundCap(slot);
  g.DrawBezier(&slot, x - r * 0.55f, y + r * 0.12f, x - r * 0.2f, y + r * 0.46f, x + r * 0.2f, y + r * 0.46f,
               x + r * 0.55f, y + r * 0.12f);
  FillCircle(g, x, y + r * 0.36f, r * 0.16f, Darken(s.bell, 0.55f));
  Pen ol(Col(0x33000000), r * 0.15f);
  g.DrawEllipse(&ol, x - r, y - r, r * 2, r * 2);
}

void DrawBowShape(Graphics& g, float x, float y, float r, const Skin& s) {
  SolidBrush b(Col(s.collar));
  GraphicsPath lw;
  lw.AddBezier(x, y, x - r * 0.5f, y - r * 0.8f, x - r * 1.35f, y - r * 0.85f, x - r * 1.15f, y);
  lw.AddBezier(x - r * 1.15f, y, x - r * 1.35f, y + r * 0.85f, x - r * 0.5f, y + r * 0.8f, x, y);
  lw.CloseFigure();
  g.FillPath(&b, &lw);
  GraphicsPath rw;
  rw.AddBezier(x, y, x + r * 0.5f, y - r * 0.8f, x + r * 1.35f, y - r * 0.85f, x + r * 1.15f, y);
  rw.AddBezier(x + r * 1.15f, y, x + r * 1.35f, y + r * 0.85f, x + r * 0.5f, y + r * 0.8f, x, y);
  rw.CloseFigure();
  g.FillPath(&b, &rw);
  FillEllipse(g, x - r * 0.72f, y - r * 0.22f, r * 0.3f, r * 0.2f, WithA(Lighten(s.collar, 0.35f), 200));
  FillEllipse(g, x + r * 0.72f, y - r * 0.22f, r * 0.3f, r * 0.2f, WithA(Lighten(s.collar, 0.35f), 200));
  FillCircle(g, x, y, r * 0.36f, s.collar);
  FillCircle(g, x - r * 0.1f, y - r * 0.1f, r * 0.13f, Lighten(s.collar, 0.4f));
}

void DrawFlowerShape(Graphics& g, float x, float y, float r, const Skin& s) {
  (void)s;
  for (int i = 0; i < 5; ++i) {
    float a = -kPi / 2 + i * 2 * kPi / 5;
    FillCircle(g, x + cosf(a) * r * 0.78f, y + sinf(a) * r * 0.78f, r * 0.5f, 0xFFFFC1D4);
  }
  FillCircle(g, x, y, r * 0.42f, 0xFFFFD666);
  FillCircle(g, x - r * 0.1f, y - r * 0.12f, r * 0.14f, 0xFFFFF2B8);
}

void DrawAccessory(Graphics& g, float x, float y, float r, const Skin& s) {
  switch (s.accessory) {
    case Accessory::None: return;
    case Accessory::Bow: DrawBowShape(g, x, y, r, s); return;
    case Accessory::Flower: DrawFlowerShape(g, x, y, r, s); return;
    default: DrawBellShape(g, x, y, r, s); return;
  }
}

void DrawSwatArm(Graphics& g, float side, float reach, const Skin& s) {
  // Wind-up: the paw lifts out to the side; strike: it sweeps down onto the pointer.
  const float t = Clamp01(reach);
  const PointF shoulder(14.0f * side, -40.0f);
  PointF paw;
  if (t < 0.6f) {
    float u = t / 0.6f;
    float e = 1.0f - (1.0f - u) * (1.0f - u);
    paw = PointF(side * (14.0f + 26.0f * e), -10.0f - 36.0f * e);
  } else {
    float v = (t - 0.6f) / 0.4f;
    float e = v * v * (3.0f - 2.0f * v);
    paw = PointF(side * (40.0f - 26.0f * e), -46.0f + 43.0f * e);
  }
  PointF ctrl(side * ((shoulder.X + paw.X) * 0.5f + 9.0f), (shoulder.Y + paw.Y) * 0.5f - 9.0f);
  GraphicsPath arm;
  arm.AddBezier(shoulder.X, shoulder.Y, ctrl.X, ctrl.Y, ctrl.X, ctrl.Y, paw.X, paw.Y);
  Pen rim(Col(Lighten(s.fur, 0.2f)), 17.6f);
  RoundCap(rim);
  g.DrawPath(&rim, &arm);
  Pen pen(Col(s.fur), 14.4f);
  RoundCap(pen);
  g.DrawPath(&pen, &arm);
  FillEllipse(g, paw.X, paw.Y, 14.2f, 13.2f, Lighten(s.fur, 0.08f));
  FillEllipse(g, paw.X - 2.5f, paw.Y - 4.2f, 7.6f, 5.2f, WithA(Lighten(s.fur, 0.24f), 120));
  if (t > 0.42f) {
    float a = Smooth(0.42f, 0.66f, t);
    int ai = static_cast<int>(255 * a);
    FillEllipse(g, paw.X, paw.Y + 3.2f, 6.0f, 4.7f, WithA(s.pawPad, ai));
    FillCircle(g, paw.X - 6.2f, paw.Y - 3.4f, 2.6f, WithA(s.pawPad, ai));
    FillCircle(g, paw.X, paw.Y - 6.0f, 2.8f, WithA(s.pawPad, ai));
    FillCircle(g, paw.X + 6.2f, paw.Y - 3.4f, 2.6f, WithA(s.pawPad, ai));
  }
  if (t > 0.62f) {
    float k = (t - 0.62f) / 0.38f;
    Pen spark(Col(WithA(0xFFC04D, static_cast<int>(230 * k))), 2.4f);
    RoundCap(spark);
    for (int i = 0; i < 3; ++i) {
      float ang = (28.0f + i * 26.0f) * kPi / 180.0f;
      float r1 = 15.0f + 2.0f * k, r2 = 21.5f + 4.0f * k;
      float dx = cosf(ang), dy = sinf(ang);
      float bx = paw.X + side * 3.0f, by = paw.Y + 4.0f;
      g.DrawLine(&spark, bx + dx * r1 * side, by + dy * r1, bx + dx * r2 * side, by + dy * r2);
    }
  }
}

namespace {

void DrawEyeFront(Graphics& g, float cx, float cy, const Pose& p, const Skin& s, int eyeMode,
                  uint32_t lineColor) {
  const float rx = 10.8f, ry = 12.2f;
  Pen line(Col(lineColor), 3.3f);
  RoundCap(line);
  if (eyeMode == 1) {  // happy: arch up
    g.DrawBezier(&line, cx - 8.8f, cy + 3.2f, cx - 5.0f, cy - 5.8f, cx + 5.0f, cy - 5.8f, cx + 8.8f, cy + 3.2f);
    return;
  }
  if (eyeMode == 2) {  // sleepy: curve down
    g.DrawBezier(&line, cx - 8.8f, cy - 1.8f, cx - 5.0f, cy + 5.6f, cx + 5.0f, cy + 5.6f, cx + 8.8f, cy - 1.8f);
    return;
  }
  float open = 1.0f - Clamp01(p.blink);
  if (open < 0.16f) {
    g.DrawBezier(&line, cx - 8.8f, cy, cx - 3.0f, cy + 1.8f, cx + 3.0f, cy + 1.8f, cx + 8.8f, cy);
    return;
  }
  float h = ry * open;
  FillEllipse(g, cx, cy, rx, h, s.eyeOuter);
  GraphicsPath iris;
  iris.AddEllipse(cx - rx + 1.5f, cy - h + 1.5f, (rx - 1.5f) * 2.0f, (h - 1.5f) * 2.0f);
  PathGradientBrush ib(&iris);
  ib.SetCenterPoint(PointF(cx, cy + 1.2f));
  ib.SetCenterColor(Col(s.eyeInner));
  int n = iris.GetPointCount();
  std::vector<Color> cols(static_cast<size_t>(n), Col(s.eyeOuter));
  ib.SetSurroundColors(cols.data(), &n);
  g.FillPath(&ib, &iris);
  float px = cx + std::clamp(p.gazeX, -1.0f, 1.0f) * 3.2f;
  float py = cy + std::clamp(p.gazeY, -1.0f, 1.0f) * 2.6f - p.lookUp * 2.2f;
  float pr = std::min(4.9f, h * 0.58f);
  FillEllipse(g, px, py, pr, pr * 1.14f, 0xFF17130F);
  FillCircle(g, px - 2.3f, py - 2.7f, 2.1f, 0xFFFFFFFF);
  FillCircle(g, px + 1.9f, py + 2.2f, 1.0f, 0xB8FFFFFF);
}

void DrawWhiskersFront(Graphics& g, const Skin& s, float breath) {
  bool dark = Lum(s.fur) < 0.5f;
  uint32_t wc = dark ? WithA(0xFFFFFF, 130) : WithA(Darken(s.fur, 0.45f), 130);
  Pen pen(Col(wc), 1.25f);
  RoundCap(pen);
  for (int side = -1; side <= 1; side += 2) {
    g.DrawLine(&pen, 22.0f * side, -84.0f, 46.0f * side, -92.0f + breath * 0.5f);
    g.DrawLine(&pen, 22.0f * side, -81.0f, 49.0f * side, -81.5f);
    g.DrawLine(&pen, 22.0f * side, -78.0f, 46.0f * side, -71.0f - breath * 0.5f);
  }
}

void DrawCollarFront(Graphics& g, const Skin& s) {
  GraphicsPath collar;
  collar.AddBezier(-24.5f, -65.5f, -13.0f, -58.0f, 13.0f, -58.0f, 24.5f, -65.5f);
  Pen pen(Col(s.collar), 7.2f);
  RoundCap(pen);
  g.DrawPath(&pen, &collar);
  Pen hl(Col(Fade(Lighten(s.collar, 0.35f), 0.75f)), 1.8f);
  RoundCap(hl);
  g.DrawBezier(&hl, -17.0f, -63.5f, -10.0f, -60.0f, 10.0f, -60.0f, 17.0f, -63.5f);
  DrawAccessory(g, 0.0f, -51.5f, 6.4f, s);
}

}  // namespace

// Front-facing sitting cat. Shared by Sit / Swat / Pet / Meow.
static void DrawSitImpl(Graphics& g, const Pose& p, const Skin& s, float swatReach) {
  const bool dark = Lum(s.fur) < 0.5f;
  const uint32_t lineColor = dark ? Lighten(s.furLight, 0.32f) : Darken(s.fur, 0.25f);
  const uint32_t pawColor = (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor)
                                ? s.accent
                                : (s.pattern == Pattern::Point ? s.accent : s.fur);
  const float breath = p.breath;

  if (p.pop > 0.001f) {
    float sc = 1.0f + 0.075f * p.pop;
    g.TranslateTransform(0, -30.0f);
    g.ScaleTransform(sc, sc);
    g.TranslateTransform(0, 30.0f);
  }

  // 1. ground shadow
  FillEllipse(g, 4.0f, 1.5f, 43.0f, 7.4f, 0x2E000000);

  // 2. tail
  {
    float sway = sinf(p.t * 2.0f) * 0.55f + sinf(p.t * 3.4f + 0.8f) * 0.22f;
    if (p.sad > 0.5f) sway *= 0.35f;
    float tx = 52.0f + sway * 9.0f;
    float ty = -59.0f - fabsf(sway) * 4.0f;
    GraphicsPath tail;
    tail.AddBezier(19.0f, -18.0f, 43.0f, -7.0f, 61.0f + sway * 5.0f, -25.0f, tx, ty);
    uint32_t tc = (s.pattern == Pattern::Point) ? s.accent : s.fur;
    Pen pen(Col(tc), 12.5f);
    RoundCap(pen);
    g.DrawPath(&pen, &tail);
    if (s.pattern == Pattern::Tabby) {
      Pen ring(Col(Fade(s.accent, 0.9f)), 3.6f);
      RoundCap(ring);
      g.DrawBezier(&ring, 36.0f, -10.5f, 47.0f, -13.0f, 55.0f, -24.0f, 54.0f, -36.0f);
    } else if (s.pattern == Pattern::Calico) {
      FillCircle(g, tx, ty, 5.6f, s.accent2);
      FillCircle(g, tx - 2.0f, ty - 1.0f, 2.0f, Lighten(s.accent2, 0.25f));
    }
  }

  // 3. hind haunches + hind paws
  for (int side = -1; side <= 1; side += 2) {
    GraphicsPath haunch;
    haunch.AddEllipse(side * 26.0f - 17.5f, -38.0f, 35.0f, 36.0f);
    FillSoft(g, haunch, side * 23.0f, -26.0f, s.fur, s.furDark);
    FillEllipse(g, side * 26.0f, -3.0f, 12.2f, 6.6f, pawColor);
    Pen toe(Col(Fade(Darken(s.fur, 0.35f), dark ? 0.55f : 0.4f)), 1.4f);
    RoundCap(toe);
    g.DrawLine(&toe, side * 26.0f - 3.6f, -5.2f, side * 26.0f - 3.8f, -1.4f);
    g.DrawLine(&toe, side * 26.0f + 3.6f, -5.2f, side * 26.0f + 3.8f, -1.4f);
  }

  // 4. body
  GraphicsPath body;
  body.AddBezier(0, -68, 14, -68, 24, -58, 30, -44);
  body.AddBezier(30, -44, 36, -32, 36, -16, 28, -9);
  body.AddBezier(28, -9, 20, -4, 10, -4, 0, -4);
  body.AddBezier(0, -4, -10, -4, -20, -4, -28, -9);
  body.AddBezier(-28, -9, -36, -16, -36, -32, -30, -44);
  body.AddBezier(-30, -44, -24, -58, -14, -68, 0, -68);
  body.CloseFigure();
  FillSoft(g, body, -4.0f, -46.0f, s.furLight, s.fur);
  {
    g.SetClip(&body, CombineModeReplace);
    FillEllipse(g, 0, -6.5f, 34.0f, 9.0f, WithA(s.furDark, 120));
    if (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor) {
      FillEllipse(g, 0, -42.0f, 18.5f, 22.0f, s.accent);
    } else if (s.pattern == Pattern::Calico) {
      FillEllipse(g, -19.0f, -34.0f, 17.0f, 14.0f, s.accent);
      FillEllipse(g, 17.0f, -26.0f, 15.0f, 12.0f, s.accent2);
    } else if (s.pattern == Pattern::Tabby) {
      Pen st(Col(Fade(s.accent, 0.85f)), 4.0f);
      RoundCap(st);
      g.DrawBezier(&st, -33.0f, -52.0f, -29.0f, -44.0f, -25.0f, -42.0f, -18.0f, -38.0f);
      g.DrawBezier(&st, -36.0f, -36.0f, -31.0f, -30.0f, -25.0f, -29.0f, -17.0f, -26.0f);
      g.DrawBezier(&st, 33.0f, -52.0f, 29.0f, -44.0f, 25.0f, -42.0f, 18.0f, -38.0f);
      g.DrawBezier(&st, 36.0f, -36.0f, 31.0f, -30.0f, 25.0f, -29.0f, 17.0f, -26.0f);
    }
    g.ResetClip();
  }

  // 5. front legs & paws
  for (int side = -1; side <= 1; side += 2) {
    bool swatThis = swatReach > 0.02f && (p.swatPaw == 0 || (p.swatPaw > 0 ? side > 0 : side < 0));
    if (swatThis) continue;
    Pen leg(Col(s.fur), 15.0f);
    RoundCap(leg);
    g.DrawLine(&leg, side * 12.5f, -36.0f, side * 12.5f, -9.0f);
    Pen legHL(Col(Fade(Lighten(s.fur, 0.14f), 0.55f)), 4.0f);
    RoundCap(legHL);
    g.DrawLine(&legHL, side * 12.5f - 2.2f, -32.0f, side * 12.5f - 2.2f, -14.0f);
    FillEllipse(g, side * 12.5f, -4.0f, 10.8f, 7.6f, pawColor);
    FillEllipse(g, side * 12.5f - 1.5f, -6.0f, 6.5f, 3.2f, WithA(Lighten(pawColor, 0.16f), 140));
    Pen toe(Col(Fade(Darken(s.fur, 0.35f), dark ? 0.55f : 0.4f)), 1.4f);
    RoundCap(toe);
    g.DrawLine(&toe, side * 12.5f - 3.3f, -1.8f, side * 12.5f - 3.4f, -6.2f);
    g.DrawLine(&toe, side * 12.5f + 3.3f, -1.8f, side * 12.5f + 3.4f, -6.2f);
  }

  // 6. head group
  {
    GraphicsState st = g.Save();
    float tiltRad = p.gazeX * 0.035f + p.petWiggle * 0.11f * sinf(p.t * 9.0f) + p.lookUp * 0.04f;
    float headDy = breath * 0.9f - p.sad * 2.6f - p.lookUp * 1.0f;
    g.TranslateTransform(0, -64.0f + headDy);
    g.RotateTransform(tiltRad * 180.0f / kPi);
    g.TranslateTransform(0, 64.0f);

    // ears behind head
    for (int side = -1; side <= 1; side += 2) {
      GraphicsState es = g.Save();
      float pivotX = 24.0f * side, pivotY = -112.0f;
      float droop = p.sad * 0.52f;
      float twitch = p.earTwitch * 0.10f * (side > 0 ? 1.0f : -0.7f) + p.lookUp * 0.06f * side;
      float angle = (droop + twitch) * (side > 0 ? 1.0f : -1.0f) * 180.0f / kPi;
      g.TranslateTransform(pivotX, pivotY);
      g.RotateTransform(angle);
      g.TranslateTransform(-pivotX, -pivotY);

      GraphicsPath ear;
      ear.AddBezier(39.0f * side, -107.0f, 42.0f * side, -122.0f, 40.0f * side, -136.0f, 33.0f * side, -139.0f);
      ear.AddBezier(33.0f * side, -139.0f, 26.0f * side, -137.0f, 17.0f * side, -128.0f, 12.0f * side, -118.0f);
      ear.CloseFigure();
      SolidBrush eb(Col((s.pattern == Pattern::Point) ? s.accent : s.fur));
      g.FillPath(&eb, &ear);
      GraphicsPath inner;
      inner.AddBezier(34.0f * side, -113.0f, 36.0f * side, -123.0f, 34.0f * side, -131.0f, 31.0f * side, -133.0f);
      inner.AddBezier(31.0f * side, -133.0f, 27.0f * side, -132.0f, 21.0f * side, -125.0f, 17.0f * side, -119.0f);
      inner.CloseFigure();
      SolidBrush ib(Col(s.earInner));
      g.FillPath(&ib, &inner);
      g.Restore(es);
    }

    // head silhouette + cheek tufts
    GraphicsPath head;
    head.AddEllipse(-41.5f, -129.5f, 83.0f, 71.0f);
    PointF tuftR[3] = {PointF(38.5f, -86.0f), PointF(51.0f, -81.5f), PointF(39.5f, -76.0f)};
    PointF tuftL[3] = {PointF(-38.5f, -86.0f), PointF(-51.0f, -81.5f), PointF(-39.5f, -76.0f)};
    head.StartFigure();
    head.AddPolygon(tuftR, 3);
    head.StartFigure();
    head.AddPolygon(tuftL, 3);
    FillSoft(g, head, -3.0f, -101.0f, s.furLight, s.fur);

    // patterns clipped to head
    {
      g.SetClip(&head, CombineModeReplace);
      if (s.pattern == Pattern::Tabby) {
        Pen st(Col(Fade(s.accent, 0.9f)), 3.6f);
        RoundCap(st);
        g.DrawLine(&st, 0.0f, -126.5f, 0.0f, -113.0f);
        g.DrawLine(&st, -10.0f, -126.0f, -8.0f, -114.5f);
        g.DrawLine(&st, 10.0f, -126.0f, 8.0f, -114.5f);
        g.DrawBezier(&st, -43.0f, -90.0f, -37.0f, -88.0f, -33.0f, -84.0f, -30.0f, -80.0f);
        g.DrawBezier(&st, 43.0f, -90.0f, 37.0f, -88.0f, 33.0f, -84.0f, 30.0f, -80.0f);
      } else if (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor) {
        FillEllipse(g, 0.0f, -70.5f, 21.0f, 15.5f, s.accent);
      } else if (s.pattern == Pattern::Calico) {
        FillEllipse(g, -26.0f, -113.0f, 22.0f, 19.0f, s.accent);
        FillEllipse(g, 24.0f, -105.0f, 21.0f, 17.0f, s.accent2);
      } else if (s.pattern == Pattern::Point) {
        FillEllipse(g, 0.0f, -87.0f, 24.0f, 18.5f, s.accent);
      }
      SolidBrush shine(Col(WithA(Lighten(s.furLight, 0.2f), dark ? 70 : 130)));
      g.FillEllipse(&shine, -27.0f, -123.0f, 30.0f, 9.0f);
      g.ResetClip();
    }

    // blush
    {
      int ba = static_cast<int>(46 + p.petWiggle * 110);
      FillEllipse(g, -27.0f, -79.5f, 7.5f, 4.0f, WithA(s.blush, ba));
      FillEllipse(g, 27.0f, -79.5f, 7.5f, 4.0f, WithA(s.blush, ba));
    }

    // eyes
    DrawEyeFront(g, -17.5f, -93.5f, p, s, p.eyeMode, lineColor);
    DrawEyeFront(g, 17.5f, -93.5f, p, s, p.eyeMode, lineColor);

    // nose
    {
      GraphicsPath nose;
      nose.AddBezier(-4.6f, -84.4f, -3.0f, -87.2f, 3.0f, -87.2f, 4.6f, -84.4f);
      nose.AddBezier(4.6f, -84.4f, 4.0f, -81.4f, 1.2f, -79.4f, 0.0f, -79.4f);
      nose.AddBezier(0.0f, -79.4f, -1.2f, -79.4f, -4.0f, -81.4f, -4.6f, -84.4f);
      nose.CloseFigure();
      SolidBrush nb(Col(s.nose));
      g.FillPath(&nb, &nose);
      FillCircle(g, -1.4f, -85.0f, 1.15f, WithA(0xFFFFFF, 150));
      Pen ph(Col(s.mouth), 1.9f);
      RoundCap(ph);
      g.DrawLine(&ph, 0.0f, -79.4f, 0.0f, -77.6f);
    }

    // mouth
    {
      Pen mp(Col(WithA(s.mouth, 235)), 2.1f);
      RoundCap(mp);
      if (p.mouth > 0.08f) {
        float m = Clamp01(p.mouth);
        FillEllipse(g, 0.0f, -74.0f + m * 1.0f, 4.2f + m * 0.7f, 2.0f + m * 4.3f, 0xFF4A2A30);
        FillEllipse(g, 0.0f, -72.0f + m * 3.0f, 2.7f, 1.1f + m * 1.9f, 0xFFF28C9B);
      } else if (p.sad > 0.5f) {
        g.DrawBezier(&mp, -4.6f, -74.4f, -2.2f, -77.6f, 2.2f, -77.6f, 4.6f, -74.4f);
      } else {
        g.DrawBezier(&mp, 0.0f, -77.4f, -1.6f, -73.9f, -4.7f, -73.6f, -6.6f, -75.9f);
        g.DrawBezier(&mp, 0.0f, -77.4f, 1.6f, -73.9f, 4.7f, -73.6f, 6.6f, -75.9f);
      }
    }

    DrawWhiskersFront(g, s, breath);
    g.Restore(st);
  }

  // 7. collar + accessory
  DrawCollarFront(g, s);

  // 8. swatting arm(s)
  if (swatReach > 0.02f) {
    if (p.swatPaw >= 0) DrawSwatArm(g, 1.0f, swatReach, s);
    if (p.swatPaw <= 0) DrawSwatArm(g, -1.0f, swatReach, s);
  }
}

// ---------- sleep (curled loaf) ----------
static void DrawSleepImpl(Graphics& g, const Pose& p, const Skin& s) {
  const bool dark = Lum(s.fur) < 0.5f;
  const float br = p.breath * 0.9f;
  const uint32_t sockColor =
      (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor) ? s.accent : (s.pattern == Pattern::Point ? s.accent : s.fur);
  FillEllipse(g, 4.0f, 1.0f, 57.0f, 8.2f, 0x2A000000);

  // tail wrapped around the front
  {
    uint32_t tc = (s.pattern == Pattern::Point) ? s.accent : s.fur;
    Pen tail(Col(tc), 11.5f);
    RoundCap(tail);
    g.DrawBezier(&tail, -44.0f, -14.0f, -22.0f, -4.0f, 20.0f, -4.0f, 42.0f, -13.0f);
    Pen tip(Col(tc), 10.5f);
    RoundCap(tip);
    g.DrawBezier(&tip, 42.0f, -13.0f, 48.0f, -16.0f, 49.0f, -23.0f, 44.0f, -27.0f);
  }

  // loaf body
  GraphicsPath body;
  body.AddEllipse(-47.0f, -52.0f - br * 0.6f, 94.0f + br * 0.5f, 48.0f + br * 1.2f);
  FillSoft(g, body, -4.0f, -38.0f, s.furLight, s.fur);
  {
    g.SetClip(&body, CombineModeReplace);
    FillEllipse(g, 0.0f, -2.0f, 50.0f, 9.0f, WithA(s.furDark, 90));
    if (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor) {
      FillEllipse(g, -6.0f, -20.0f, 30.0f, 16.0f, s.accent);
    } else if (s.pattern == Pattern::Calico) {
      FillEllipse(g, -20.0f, -36.0f, 19.0f, 15.0f, s.accent);
      FillEllipse(g, 14.0f, -26.0f, 17.0f, 13.0f, s.accent2);
    } else if (s.pattern == Pattern::Tabby) {
      Pen st(Col(Fade(s.accent, 0.85f)), 4.0f);
      RoundCap(st);
      g.DrawBezier(&st, -10.0f, -52.0f, -8.0f, -44.0f, -6.0f, -40.0f, -2.0f, -34.0f);
      g.DrawBezier(&st, 8.0f, -52.0f, 10.0f, -44.0f, 12.0f, -40.0f, 16.0f, -34.0f);
      g.DrawBezier(&st, 26.0f, -48.0f, 28.0f, -42.0f, 30.0f, -38.0f, 34.0f, -34.0f);
    }
    g.ResetClip();
  }
  FillEllipse(g, 30.0f, -8.0f, 12.0f, 6.2f, sockColor);

  // resting head
  {
    GraphicsState st = g.Save();
    g.TranslateTransform(-27.0f, -30.0f);
    g.RotateTransform(-10.0f + p.breath * 1.2f);
    for (int side = -1; side <= 1; side += 2) {
      GraphicsState es = g.Save();
      g.TranslateTransform(side * 13.0f, -16.0f);
      g.RotateTransform(side * 28.0f + p.earTwitch * 8.0f);
      g.TranslateTransform(-side * 13.0f, 16.0f);
      GraphicsPath ear;
      ear.AddBezier(24.0f * side, -9.0f, 26.0f * side, -21.0f, 23.0f * side, -32.0f, 17.0f * side, -33.0f);
      ear.AddBezier(17.0f * side, -33.0f, 11.0f * side, -30.0f, 4.0f * side, -22.0f, 2.0f * side, -14.0f);
      ear.CloseFigure();
      SolidBrush eb(Col((s.pattern == Pattern::Point) ? s.accent : s.fur));
      g.FillPath(&eb, &ear);
      g.Restore(es);
    }
    GraphicsPath head;
    head.AddEllipse(-25.5f, -25.5f, 51.0f, 49.0f);
    FillSoft(g, head, -4.0f, -8.0f, s.furLight, s.fur);
    {
      g.SetClip(&head, CombineModeReplace);
      if (s.pattern == Pattern::Tabby) {
        Pen st(Col(Fade(s.accent, 0.9f)), 3.2f);
        RoundCap(st);
        g.DrawLine(&st, 0.0f, -24.0f, 0.0f, -14.0f);
        g.DrawLine(&st, -7.0f, -23.0f, -5.5f, -15.0f);
        g.DrawLine(&st, 7.0f, -23.0f, 5.5f, -15.0f);
      } else if (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor) {
        FillEllipse(g, 0.0f, 12.0f, 16.0f, 13.0f, s.accent);
      } else if (s.pattern == Pattern::Calico) {
        FillEllipse(g, -14.0f, -15.0f, 14.0f, 12.0f, s.accent);
        FillEllipse(g, 15.0f, -8.0f, 13.0f, 11.0f, s.accent2);
      } else if (s.pattern == Pattern::Point) {
        FillEllipse(g, 0.0f, 3.0f, 17.0f, 14.0f, s.accent);
      }
      g.ResetClip();
    }
    const uint32_t arcColor = dark ? Lighten(s.furLight, 0.32f) : Darken(s.fur, 0.25f);
    Pen eye(Col(arcColor), 3.0f);
    RoundCap(eye);
    g.DrawBezier(&eye, -15.0f, -2.0f, -11.0f, 4.5f, -6.0f, 4.5f, -2.0f, -2.0f);
    g.DrawBezier(&eye, 2.0f, -2.0f, 6.0f, 4.5f, 11.0f, 4.5f, 15.0f, -2.0f);
    FillEllipse(g, -15.0f, 6.5f, 5.2f, 2.8f, WithA(s.blush, 70));
    FillEllipse(g, 15.0f, 6.5f, 5.2f, 2.8f, WithA(s.blush, 70));
    FillEllipse(g, 0.0f, 6.5f, 3.6f, 2.6f, s.nose);
    Pen mp(Col(WithA(s.mouth, 220)), 1.8f);
    RoundCap(mp);
    g.DrawBezier(&mp, 0.0f, 9.0f, 0.9f, 11.4f, 3.0f, 11.4f, 4.2f, 9.8f);
    g.DrawBezier(&mp, 0.0f, 9.0f, -0.9f, 11.4f, -3.0f, 11.4f, -4.2f, 9.8f);
    const uint32_t wc = dark ? WithA(0xFFFFFF, 115) : WithA(Darken(s.fur, 0.45f), 115);
    Pen wh(Col(wc), 1.15f);
    RoundCap(wh);
    g.DrawLine(&wh, -15.0f, 8.0f, -27.0f, 4.0f);
    g.DrawLine(&wh, -15.0f, 10.5f, -28.0f, 10.5f);
    g.DrawLine(&wh, 15.0f, 8.0f, 27.0f, 4.0f);
    g.DrawLine(&wh, 15.0f, 10.5f, 28.0f, 10.5f);
    g.Restore(st);
  }
  FillEllipse(g, -3.0f, -9.0f, 14.0f, 6.4f, sockColor);
}

// ---------- roll (curled ball spinning) ----------
static void DrawRollImpl(Graphics& g, const Pose& p, const Skin& s) {
  const bool dark = Lum(s.fur) < 0.5f;
  const uint32_t sockColor =
      (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor) ? s.accent : (s.pattern == Pattern::Point ? s.accent : s.fur);
  FillEllipse(g, 0.0f, 1.0f, 30.0f, 6.0f, 0x22000000);
  float fade = sinf(Clamp01(p.t / 0.75f) * kPi);
  {
    Pen arc(Col(WithA(0xF5B56B, static_cast<int>(150 * fade))), 2.6f);
    RoundCap(arc);
    g.DrawArc(&arc, -40.0f, -74.0f, 80.0f, 80.0f, 195.0f, 70.0f);
    g.DrawArc(&arc, -34.0f, -68.0f, 68.0f, 68.0f, 15.0f, 60.0f);
  }
  GraphicsState rollState = g.Save();
  g.TranslateTransform(0.0f, -34.0f);
  g.RotateTransform(p.rollAngle * 180.0f / kPi);

  GraphicsPath body;
  body.AddEllipse(-28.0f, -28.0f, 56.0f, 56.0f);
  FillSoft(g, body, -6.0f, -8.0f, s.furLight, s.fur);
  {
    g.SetClip(&body, CombineModeReplace);
    if (s.pattern == Pattern::Tuxedo || s.pattern == Pattern::Bicolor) {
      FillEllipse(g, 8.0f, 10.0f, 18.0f, 15.0f, s.accent);
    } else if (s.pattern == Pattern::Calico) {
      FillEllipse(g, -14.0f, -6.0f, 15.0f, 13.0f, s.accent);
      FillEllipse(g, 12.0f, 10.0f, 14.0f, 12.0f, s.accent2);
    } else if (s.pattern == Pattern::Tabby) {
      Pen st(Col(Fade(s.accent, 0.85f)), 3.6f);
      RoundCap(st);
      g.DrawBezier(&st, -22.0f, -10.0f, -16.0f, -2.0f, -12.0f, 4.0f, -14.0f, 12.0f);
      g.DrawBezier(&st, -8.0f, -24.0f, -2.0f, -14.0f, 2.0f, -8.0f, 0.0f, 2.0f);
    }
    g.ResetClip();
  }
  // tail wrapped around the ball
  {
    uint32_t tc = (s.pattern == Pattern::Point) ? s.accent : s.fur;
    Pen tail(Col(tc), 10.0f);
    RoundCap(tail);
    g.DrawBezier(&tail, -22.0f, 16.0f, -26.0f, 30.0f, 0.0f, 34.0f, 18.0f, 27.0f);
  }
  // tucked head
  {
    GraphicsState hs = g.Save();
    g.TranslateTransform(-9.0f, -6.0f);
    g.RotateTransform(-20.0f);
    for (int side = -1; side <= 1; side += 2) {
      GraphicsPath ear;
      ear.AddBezier(15.0f * side, -12.0f, 17.0f * side, -22.0f, 15.0f * side, -30.0f, 10.0f * side, -31.0f);
      ear.AddBezier(10.0f * side, -31.0f, 5.0f * side, -29.0f, 2.0f * side, -24.0f, 2.0f * side, -20.0f);
      ear.CloseFigure();
      SolidBrush eb(Col((s.pattern == Pattern::Point) ? s.accent : s.fur));
      g.FillPath(&eb, &ear);
    }
    GraphicsPath head;
    head.AddEllipse(-17.0f, -17.0f, 34.0f, 34.0f);
    FillSoft(g, head, -3.0f, -5.0f, s.furLight, s.fur);
    const uint32_t arcColor = dark ? Lighten(s.furLight, 0.32f) : Darken(s.fur, 0.25f);
    Pen eye(Col(arcColor), 2.6f);
    RoundCap(eye);
    g.DrawBezier(&eye, -10.0f, 0.0f, -6.0f, -5.0f, -1.0f, -5.0f, 0.5f, 1.0f);
    g.DrawBezier(&eye, 2.5f, 1.0f, 4.0f, -5.0f, 9.0f, -5.0f, 12.5f, 0.0f);
    FillEllipse(g, 1.5f, 6.0f, 2.8f, 2.0f, s.nose);
    g.Restore(hs);
  }
  // tucked paws
  FillEllipse(g, 2.0f, 15.0f, 7.5f, 5.0f, sockColor);
  FillEllipse(g, 15.0f, 10.0f, 6.5f, 4.6f, sockColor);
  g.Restore(rollState);
}

// ---------- text wrapping + speech bubble ----------
namespace {

std::vector<std::wstring> WrapLines(Graphics& g, const std::wstring& text, float em, float maxW, int maxLines) {
  std::vector<std::wstring> lines;
  std::wstring cur;
  for (wchar_t ch : text) {
    if (ch == L'\n') {
      lines.push_back(cur);
      cur.clear();
      continue;
    }
    if (ch == L'\r') continue;
    std::wstring test = cur + ch;
    if (!cur.empty() && MeasureTextW(g, test, em, false, L"Microsoft YaHei UI") > maxW) {
      lines.push_back(cur);
      cur.clear();
      if (ch == L' ') continue;
      cur += ch;
    } else {
      cur = test;
    }
  }
  if (!cur.empty()) lines.push_back(cur);
  if (static_cast<int>(lines.size()) > maxLines) {
    lines.resize(static_cast<size_t>(maxLines));
    lines.back() += L"…";
  }
  return lines;
}

void DrawBubble(Graphics& g, const FxView& fx) {
  float total = std::max(0.2f, fx.bubbleDur);
  float remain = total - fx.bubbleT;
  float alpha = Clamp01(fx.bubbleT * 8.0f) * Clamp01(remain * 5.0f);
  if (alpha <= 0.01f) return;

  float em = 13.0f;
  float maxW = 206.0f;
  std::vector<std::wstring> lines = WrapLines(g, fx.bubbleText, em, maxW, 2);
  if (lines.size() == 2 && lines[1].size() > 18) {
    em = 11.0f;
    lines = WrapLines(g, fx.bubbleText, em, maxW, 3);
  }
  if (lines.empty()) return;
  float lineH = em * 1.34f;
  float maxLineW = 0.0f;
  for (const auto& ln : lines) maxLineW = std::max(maxLineW, MeasureTextW(g, ln, em, false, L"Microsoft YaHei UI"));
  float padX = 10.0f, padY = 7.5f;
  float w = std::min(maxW, maxLineW + 2.0f) + padX * 2.0f;
  float h = lineH * static_cast<float>(lines.size()) + padY * 2.0f;
  float bottom = -150.0f;
  float left = -w / 2.0f;
  float top = bottom - h;

  float sc = 0.86f + 0.14f * Clamp01(fx.bubbleT / 0.14f);
  GraphicsState bs = g.Save();
  g.TranslateTransform(0, bottom);
  g.ScaleTransform(sc, sc);
  g.TranslateTransform(0, -bottom);

  GraphicsPath bp;
  MakeRoundedRect(bp, left, top, w, h, 9.0f);
  SolidBrush fill(Col(WithA(0xFDFBF7, static_cast<int>(246 * alpha))));
  g.FillPath(&fill, &bp);
  Pen border(Col(WithA(0x2B2A33, static_cast<int>(50 * alpha))), 1.3f);
  g.DrawPath(&border, &bp);
  PointF tailPts[3] = {PointF(-5.5f, bottom - 0.6f), PointF(5.5f, bottom - 0.6f), PointF(0.0f, bottom + 8.5f)};
  GraphicsPath tail;
  tail.AddPolygon(tailPts, 3);
  g.FillPath(&fill, &tail);
  g.DrawLine(&border, -5.5f, bottom - 0.6f, 0.0f, bottom + 8.2f);
  g.DrawLine(&border, 0.0f, bottom + 8.2f, 5.5f, bottom - 0.6f);
  for (size_t i = 0; i < lines.size(); ++i) {
    DrawTextC(g, lines[i], 0.0f, top + padY + lineH * (static_cast<float>(i) + 0.5f), em,
              WithA(0x262530, static_cast<int>(255 * alpha)), false, L"Microsoft YaHei UI");
  }
  g.Restore(bs);
}

}  // namespace

}  // namespace art

// ---------- scene ----------
void DrawScene(Gdiplus::Graphics& g, const Pose& p, const Skin& skin, const FxView& fx) {
  using namespace art;
  GraphicsState sceneState = g.Save();
  g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
  g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
  g.SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);
  g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
  g.TranslateTransform(kAnchorX, kAnchorY);

  bool side = (p.anim == Anim::Walk || p.anim == Anim::Run || p.anim == Anim::Drag);
  if (side && p.facing < 0) g.ScaleTransform(-1.0f, 1.0f);

  switch (p.anim) {
    case Anim::Walk: DrawSide(g, p, skin, 0); break;
    case Anim::Run: DrawSide(g, p, skin, 1); break;
    case Anim::Drag: DrawSide(g, p, skin, 2); break;
    case Anim::Roll: DrawRollImpl(g, p, skin); break;
    case Anim::Sleep: DrawSleepImpl(g, p, skin); break;
    case Anim::Swat: {
      float t = Clamp01(p.t / 0.30f);
      float reach = Smooth(0.0f, 0.30f, t) * (1.0f - Smooth(0.55f, 1.0f, t));
      Pose q = p;
      q.eyeMode = 0;
      DrawSitImpl(g, q, skin, reach);
      break;
    }
    case Anim::Pet: {
      Pose q = p;
      q.eyeMode = 1;
      q.petWiggle = 1.0f;
      DrawSitImpl(g, q, skin, 0.0f);
      break;
    }
    case Anim::Meow:
    case Anim::Sit:
    default:
      DrawSitImpl(g, p, skin, 0.0f);
      break;
  }

  if (side && p.facing < 0) g.ScaleTransform(-1.0f, 1.0f);

  // ---- effects (anchor-relative, not mirrored) ----
  if (p.anim == Anim::Sleep) {
    for (int i = 0; i < 3; ++i) {
      float u = fmodf(p.t / 2.4f + i / 3.0f, 1.0f);
      float a = sinf(u * kPi);
      float zx = -26.0f + 44.0f * u + sinf(u * 6.28f + static_cast<float>(i)) * 3.0f;
      float zy = -70.0f - 46.0f * u;
      wchar_t ch[2] = {i == 2 ? L'Z' : L'z', 0};
      DrawTextC(g, ch, zx, zy, 13.0f + u * 10.0f, WithA(0x8E86E0, static_cast<int>(235 * a)), true, L"Segoe UI");
    }
  }

  if (fx.ringT >= 0.0f && fx.ringT < 1.0f) {
    float t = fx.ringT;
    float rr = 5.0f + 25.0f * t;
    int a = static_cast<int>((1.0f - t) * (1.0f - t) * 200);
    Pen ring(Col(WithA(0xFF6A4A, a)), 3.2f - 1.6f * t);
    g.DrawEllipse(&ring, -rr, -rr, rr * 2.0f, rr * 2.0f);
    Pen sp(Col(WithA(0xFF8A5A, a)), 2.2f);
    RoundCap(sp);
    for (int i = 0; i < 6; ++i) {
      float ang = i * kPi / 3.0f + 0.3f;
      float r1 = rr + 3.0f;
      float r2 = rr + 9.0f - 4.0f * t;
      g.DrawLine(&sp, cosf(ang) * r1, sinf(ang) * r1, cosf(ang) * r2, sinf(ang) * r2);
    }
  }

  if (fx.noteT >= 0.0f && fx.noteT < 1.0f) {
    float t = fx.noteT;
    float ny = -92.0f - 16.0f * t + sinf(t * 14.0f) * 2.5f;
    DrawTextC(g, L"♪", 46.0f + 6.0f * t, ny, 21.0f + 6.0f * t,
              WithA(0xEE7B1A, static_cast<int>(240 * (1.0f - t * t))), true, L"Segoe UI Symbol");
    DrawTextC(g, L"♫", 55.0f + 4.0f * t, ny - 22.0f - 6.0f * t, 15.0f + 3.0f * t,
              WithA(0xF2A03C, static_cast<int>(205 * (1.0f - t * t))), true, L"Segoe UI Symbol");
  }

  int hi = 0;
  for (const auto& h : fx.hearts) {
    if (h.age < 0.0f || h.age > h.life) {
      ++hi;
      continue;
    }
    float k = Clamp01(h.age / h.life);
    float alpha = Clamp01(h.age * 6.0f) * (1.0f - k);
    float hx = h.x + sinf(h.age * 5.0f + hi * 1.7f) * 4.0f;
    float hy = h.y - 34.0f * h.age;
    float sz = (5.8f + 2.6f * k) * h.size;
    GraphicsPath hp;
    MakeHeart(hp, hx, hy, sz);
    SolidBrush hb(Col(WithA(0xFF6B8A, static_cast<int>(235 * alpha))));
    g.FillPath(&hb, &hp);
    ++hi;
  }

  if (fx.showMarker) {
    float a = std::clamp(fx.markerAlpha, 0.0f, 1.0f);
    FillCircle(g, 0.0f, 0.0f, 7.6f, WithA(0xFF5A3C, static_cast<int>(60 * a)));
    FillCircle(g, 0.0f, 0.0f, 4.8f, WithA(0xFF6A4A, static_cast<int>(120 * a)));
    FillCircle(g, 0.0f, 0.0f, 3.4f, WithA(0xFF5A3C, static_cast<int>(248 * a)));
    FillCircle(g, -1.0f, -1.1f, 1.2f, WithA(0xFFFFFF, static_cast<int>(215 * a)));
  }

  if (!fx.bubbleText.empty()) DrawBubble(g, fx);

  g.Restore(sceneState);
}

// ---------- app icon ----------
void DrawIcon(Gdiplus::Bitmap& bmp, const Skin& skin) {
  using namespace art;
  Graphics g(&bmp);
  const int w = static_cast<int>(bmp.GetWidth());
  const int h = static_cast<int>(bmp.GetHeight());
  g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
  g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
  g.SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);
  g.Clear(Col(0x00000000));

  GraphicsPath bg;
  MakeRoundedRect(bg, w * 0.02f, h * 0.02f, w * 0.96f, h * 0.96f, w * 0.23f);
  LinearGradientBrush lb(PointF(0, 0), PointF(0, static_cast<float>(h)), Col(0xFF3F756D), Col(0xFF16302E));
  g.FillPath(&lb, &bg);
  // soft glow behind the cat
  {
    GraphicsPath glow;
    glow.AddEllipse(w * 0.18f, h * 0.12f, w * 0.64f, h * 0.64f);
    FillSoft(g, glow, w * 0.5f, h * 0.36f, 0x55FFF1C9, 0x00FFF1C9);
  }

  g.SetClip(&bg, Gdiplus::CombineModeReplace);
  Pose p;
  p.anim = Anim::Sit;
  p.t = 0.6f;
  p.breath = 0.0f;
  const float f = static_cast<float>(w) / 112.0f;
  g.TranslateTransform(w * 0.5f, h * 0.57f);
  g.ScaleTransform(f, f);
  g.TranslateTransform(0.0f, 93.0f);
  DrawSitImpl(g, p, skin, 0.0f);
  g.ResetClip();
}

}  // namespace fp