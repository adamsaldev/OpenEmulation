// The controls, shared by the processor and graphics card paths so both read them the same way.
#pragma once
#include "oe_core.h"
// Order on screen. Never reorder: saved projects depend on it. Only ever add at the end.
enum { P_LAYER, P_INPUT, P_OUTPUT, P_LOOK, P_STRENGTH, P_COLOR, P_EXPOSURE, P_CONTRAST, P_DEPTH, P_PUNCH, P_WARMTH, P_TINT, P_FADE, P_RANGE, P_COLOR_END,
       P_FILM, P_FORMAT, P_HALATION, P_BLOOM, P_GRAIN, P_FILM_END, P_COUNT };
// Footage is converted before this effect, so Input lists only spaces people convert to. These are the engine's ids for them.
// Saved projects store the position, so new inputs go at the end.
static const int OE_INPUT_IDS[] = {0, 9, 10, 8, 6};  // Rec.709, SDR Rec.2020, Display P3, ACEScct, DaVinci Intermediate
enum { OE_INPUTS = sizeof(OE_INPUT_IDS) / sizeof(OE_INPUT_IDS[0]) };
inline bool oeIsMenu(int i) { return i == P_INPUT || i == P_OUTPUT || i == P_LOOK || i == P_FORMAT; }
inline bool oeIsGroup(int i) { return i == P_COLOR || i == P_COLOR_END || i == P_FILM || i == P_FILM_END; }
// v holds one number per control: sliders as shown on screen, menus counted from 0.
inline OeParams oeFromControls(const double (&v)[P_COUNT], int frame) {
  auto menu = [&](int i, int n) { int k = (int)v[i]; return k < 0 ? 0 : k >= n ? n - 1 : k; };
  auto f = [&](int i) { return (float)v[i]; };
  static const float GATES[] = {5.8f, 12.5f, 24.9f, 52.0f};
  OeParams o;
  { int k = (int)v[P_INPUT]; o.input = OE_INPUT_IDS[k < 0 || k >= OE_INPUTS ? 0 : k]; }  // an old camera choice falls back to Rec.709
  const int out = menu(P_OUTPUT, 6);
  // Auto returns the picture in the space it came in.
  o.output = out > 0 ? out - 1 : o.input == 9 ? 1 : o.input == 10 ? 2 : o.input == 8 ? 3 : o.input == 6 ? 4 : 0;
  o.look = menu(P_LOOK, oeLookCount());
  o.strength = f(P_STRENGTH) * 0.01f; o.ev = f(P_EXPOSURE); o.contrast = f(P_CONTRAST) * 0.01f; o.depth = f(P_DEPTH) * 0.01f; o.punch = f(P_PUNCH) * 0.01f;
  o.warmth = f(P_WARMTH) * 0.01f; o.tint = f(P_TINT) * 0.01f; o.fade = f(P_FADE) * 0.01f; o.range = f(P_RANGE) * 0.01f;
  o.gateMm = GATES[menu(P_FORMAT, 4)];
  o.halation = f(P_HALATION) * 0.01f; o.bloom = f(P_BLOOM) * 0.01f; o.grain = f(P_GRAIN) * 0.01f;
  o.frame = frame;
  return o;
}
