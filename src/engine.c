// OpenEmulation film engine. Shared source: build.mjs turns this into GLSL (app) and DCTL (Resolve).
// Written from published film data and physics. See SCIENCE.md for sources.

__DEVICE__ float sig(float x) { return 1.0f / (1.0f + _expf(-_clampf(x, -40.0f, 40.0f))); }
__DEVICE__ float softplus(float x) { return x > 20.0f ? x : _logf(1.0f + _expf(_fmaxf(x, -40.0f))); }

// ---- 1. Camera encodings to linear light (18% grey = 0.18) ----
__DEVICE__ float tenTo(float x) { return _exp2f(x * 3.32192809f); }
__DEVICE__ float decode1b(float x, int s) {
  if (s == 12) return x >= 0.0f ? (_exp2f(14.0f * (x - 0.0928641251f) / 0.9071358749f + 6.0f) - 64.0f) / 2231.8263091f
                      : x * 0.1135972086f - 0.0180569961f;                           // ARRI LogC4
  // Canon Log 2 and 3 are recorded full range: v1.2 constants, code value / 1023 (0% black is code 95 and 128)
  if (s == 13) return x < 0.092864125f ? -(tenTo((0.092864125f - x) / 0.24136077f) - 1.0f) * 0.9f / 87.09937546f
                      : (tenTo((x - 0.092864125f) / 0.24136077f) - 1.0f) * 0.9f / 87.09937546f; // Canon Log 2
  if (s == 14) {                                                                     // Canon Log 3
    if (x < 0.097465473f) return -(tenTo((0.12783901f - x) / 0.36726845f) - 1.0f) * 0.9f / 14.98325f;
    if (x <= 0.15277891f) return (x - 0.12512219f) * 0.9f / 1.9754798f;
    return (tenTo((x - 0.12240537f) / 0.36726845f) - 1.0f) * 0.9f / 14.98325f;
  }
  if (s == 15) return x < 0.0f ? x / 15.1927f - 0.01f : (tenTo(x / 0.224282f) - 1.0f) / 155.975327f - 0.01f; // RED Log3G10
  if (s == 16) {                                                                     // Nikon N-Log
    float t = x * 1023.0f / 650.0f;
    return x < 452.0f / 1023.0f ? t * t * t - 0.0075f : _expf((x * 1023.0f - 619.0f) / 150.0f);
  }
  if (s == 17) return x < 0.100537775f ? (x - 0.092864f) / 8.735631f : (tenTo((x - 0.790453f) / 0.344676f) - 0.009468f) / 0.555556f; // F-Log
  if (s == 18) return x < 0.100686685f ? (x - 0.092864f) / 8.799461f : (tenTo((x - 0.384316f) / 0.245281f) - 0.064829f) / 5.555556f; // F-Log2
  return x <= 0.14f ? (x - 0.0929f) / 6.025f : (tenTo(3.89616f * x - 2.27752f) - 0.0108f) / 0.9892f; // DJI D-Log
}
__DEVICE__ float decode1(float x, int s) {
  if (s == 0 || s == 9 || s == 10) return _powf(_fmaxf(x, 0.0f), 2.2f);                         // Rec.709, SDR Rec.2020, Display P3
  if (s == 1) return 0.18f * _exp2f((x - 0.42f) * 9.0f);                             // unknown flat / log
  if (s == 2 || s == 11 || s == 20) return x >= 171.2102946929f / 1023.0f ? _powf(10.0f, (x * 1023.0f - 420.0f) / 261.5f) * 0.19f - 0.01f
                     : (x * 1023.0f - 95.0f) * 0.01125f / (171.2102946929f - 95.0f); // S-Log3
  if (s == 3) return x > 5.367655f * 0.010591f + 0.092809f ? (_powf(10.0f, (x - 0.385537f) / 0.247190f) - 0.052272f) / 5.555556f
                     : (x - 0.092809f) / 5.367655f;                                  // LogC3 EI800
  if (s == 4) return x < 0.181f ? (x - 0.125f) / 5.6f : _powf(10.0f, (x - 0.598206f) / 0.241514f) - 0.00873f; // V-Log
  if (s == 5) {                                                                      // Apple Log
    float pt = 47.28711236f * (0.01f + 0.05641088f) * (0.01f + 0.05641088f);
    if (x >= pt) return _exp2f((x - 0.69336945f) / 0.08550479f) - 0.00964052f;
    return _sqrtf(_fmaxf(x, 0.0f) / 47.28711236f) - 0.05641088f;
  }
  if (s == 6) return x > 0.02740668f ? _exp2f(x / 0.07329248f - 7.0f) - 0.0075f : x / 10.44426855f; // DaVinci Intermediate
  if (s == 8) return x > 0.155251142f ? _exp2f(x * 17.52f - 9.72f) : (x - 0.0729055342f) / 10.5402377417f; // ACEScct
  if (s > 11) return decode1b(x, s);
  return x > 0.13388378f ? _expf((x - 0.5300133392f) / 0.0869287606f) - 0.0054940724f
                     : (x - 0.0924657534f) / 8.2836059324f;                          // Blackmagic Film Gen 5
}

__DEVICE__ float compress1(float c, float mx, float t) {
  float d = (mx - c) / mx;
  if (d < t) return c;
  float x = (d - t) / (1.0f - t);
  return mx * (1.0f - (t + (1.0f - t) * x / (1.0f + x)));
}

// S-Log3 converted with the contrast and colour style of Sony's LC-709 Type A monitoring LUT, instead of plainly.
// Our own approximation, fitted to how that LUT behaves (colour mix, one tone curve, colour mix); no LUT data is included.
__DEVICE__ float bend(float x, float at, float k) { return softplus((x - at) * k) / k; }
__DEVICE__ float lc709Curve(float v) {
  float x = v >= 0.01125f ? (420.0f + _log2f((v + 0.01f) / 0.19f) * 78.7193440f) / 1023.0f
                          : (v * 6774.2484127f + 95.0f) / 1023.0f;
  float d = 0.000143f + 2.379838f * (bend(x, 0.265586f, 9.771412f) - bend(x, 0.737038f, 14.135864f))
          + 0.760660f * bend(x, 0.320932f, 36.268619f) - 1.099418f * bend(x, 0.370909f, 18.329036f);
  return _powf(_clampf(d, 0.0f, 1.0f), 2.2f);
}
__DEVICE__ float3 lc709Style(float3 m) {
  float r = lc709Curve(m.x), g = lc709Curve(m.y), b = lc709Curve(m.z);
  return make_float3(_clampf(1.287414f * r - 0.210338f * g - 0.077076f * b, 0.0f, 1.0f),
                     _clampf(0.046425f * r + 1.116252f * g - 0.162677f * b, 0.0f, 1.0f),
                     _clampf(0.036974f * r - 0.051697f * g + 1.014723f * b, 0.0f, 1.0f));
}

// Decode, convert gamut to Rec.709, fold out-of-gamut colour back in, then normalise exposure.
__DEVICE__ float3 sceneLinear(float3 c, int s, float ev, float range) {
  float r = decode1(c.x, s), g = decode1(c.y, s), b = decode1(c.z, s);
  float3 m = gamut709(r, g, b, s);
  if (s == 20) m = lc709Style(m);
  float mx = _fmaxf(m.x, _fmaxf(m.y, m.z));
  if (mx < 0.00002f) return make_float3(0.00002f, 0.00002f, 0.00002f);
  r = compress1(m.x, mx, 0.8f); g = compress1(m.y, mx, 0.8f); b = compress1(m.z, mx, 0.8f);
  // range expands flat footage around mid grey, equally for all channels in log space
  r = 0.18f * _exp2f(_clampf((_log2f(_fmaxf(r, 0.00002f) / 0.18f) + ev) * range, -12.0f, 8.0f));
  g = 0.18f * _exp2f(_clampf((_log2f(_fmaxf(g, 0.00002f) / 0.18f) + ev) * range, -12.0f, 8.0f));
  b = 0.18f * _exp2f(_clampf((_log2f(_fmaxf(b, 0.00002f) / 0.18f) + ev) * range, -12.0f, 8.0f));
  return make_float3(r, g, b);
}

// Clipped highlights carry less light than the real scene did. Restore some so halation has fuel.
__DEVICE__ float3 glowSource(float3 l) {
  float y = _fmaxf(l.x, _fmaxf(l.y, l.z));
  float k = _clampf((y - 0.55f) / 0.9f, 0.0f, 1.0f);
  k = 1.0f + 3.0f * k * k;
  return make_float3(l.x * k, l.y * k, l.z * k);
}

// Rec.709 footage already had its highlights squeezed to fit a screen. Unsqueeze them so white sits
// about 4 stops over mid grey, where a negative expects it. Log footage passes through untouched.
__DEVICE__ float3 restore(float3 l, int s) {
  if (s != 0 && s != 9 && s != 10 && s != 20) return l;
  float y = _clampf(_fmaxf(l.x, _fmaxf(l.y, l.z)), 0.0f, 1.0f);
  float k = 1.0f + 2.0f * y * y;
  return make_float3(l.x * k, l.y * k, l.z * k);
}

// ---- 2. Halation and bloom: light scattered back through the emulsion ----
__DEVICE__ float3 addGlow(float3 l, float3 hal, float3 blm, float halation, float bloom) {
  float b = 0.22f * bloom;
  float r = l.x + (blm.x - l.x) * b, g = l.y + (blm.y - l.y) * b, z = l.z + (blm.z - l.z) * b;
  // red layer sits deepest, next to the base, so it catches most of the reflection (30 : 3 : 1)
  r += hal.x * 0.150f * halation;
  g += hal.y * 0.015f * halation;
  z += hal.z * 0.005f * halation;
  return make_float3(_fmaxf(r, 0.00002f), _fmaxf(g, 0.00002f), _fmaxf(z, 0.00002f));
}

// ---- 3. Negative characteristic curve: density above base, x in stops from mid grey ----
__DEVICE__ float negCurve(float x, float slope) {
  return slope * (softplus(x + 4.85f) - 1.7f * softplus((x - 8.0f) / 1.7f));
}

// ---- 4. Print characteristic curve, anchored so mid grey lands on the aim density ----
__DEVICE__ float printCurve(float x, float k, float aim) {
  float x0 = -_logf(PRINT_DMAX / aim - 1.0f);
  return PRINT_DMAX * sig(x0 + k * x);
}

// ---- 5. Grain: unit-variance noise, one value per colour layer ----
__DEVICE__ float hash1(float x, float y, float z) {
  float a = x * 0.1031f, b = y * 0.1030f, c = z * 0.0973f;
  a -= _floorf(a); b -= _floorf(b); c -= _floorf(c);
  float d = a * (b + 33.33f) + b * (c + 33.33f) + c * (a + 33.33f);
  a += d; b += d; c += d;
  a = (a + b) * c;
  return a - _floorf(a);
}
__DEVICE__ float3 grainNoise(float px, float py, float cell, float seed) {
  float x = px / cell, y = py / cell;
  float ix = _floorf(x), iy = _floorf(y);
  float r = 0.0f, g = 0.0f, b = 0.0f, w2 = 0.0f;
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    float cx = ix + (float)(i), cy = iy + (float)(j);
    float dx = x - cx - 0.5f, dy = y - cy - 0.5f;
    float w = _expf(-(dx * dx + dy * dy) * 2.2f);
    r += w * (hash1(cx, cy, seed) - 0.5f);
    g += w * (hash1(cx, cy, seed + 17.0f) - 0.5f);
    b += w * (hash1(cx, cy, seed + 41.0f) - 0.5f);
    w2 += w * w;
  }
  float n = 3.4641f / _sqrtf(w2);
  return make_float3(r * n, g * n, b * n);
}
// Binomial grain statistics: strongest where a layer is part developed. Selwyn: sigma falls with sample size.
__DEVICE__ float grainSigma(float dens, float sigma48, float cellUm) {
  float p = _clampf(dens / 2.0f, 0.02f, 0.98f);
  return sigma48 * 42.54f / cellUm * 2.0f * _sqrtf(p * (1.0f - p));
}

// Primary lean. Real dyes overlap, so pure hues drift (blue to cyan, red to orange). Pull the middle layer
// towards the weakest one: no effect on greys, pure primaries or pure secondaries, strongest in between.
// Orange hues (skin) get a gentler pull so faces stay natural. Values are in stops.
__DEVICE__ float3 primaryLean(float r, float g, float b, float amt) {
  float mx = _fmaxf(r, _fmaxf(g, b)), mn = _fminf(r, _fminf(g, b));
  float c = mx - mn;
  if (c < 0.0001f) return make_float3(r, g, b);
  float md = r + g + b - mx - mn;
  float t = (md - mn) / c;
  float w = amt * c * c / (c * c + 2.5f);  // pale colours (sky, white shirts) barely move
  if (g >= mx) w *= 0.25f;                 // film greens stay olive, not neon
  if (r >= g && g >= b) {
    float s = _clampf((t - 0.12f) / 0.2f, 0.0f, 1.0f);
    float back = _clampf((t - 0.7f) / 0.3f, 0.0f, 1.0f);
    w *= 1.0f - 0.75f * s * s * (3.0f - 2.0f * s) * (1.0f - back);
  }
  float pull = 1.0f - w * (1.0f - t);
  return make_float3(mn + (r - mn) * (r >= mx ? 1.0f : pull), mn + (g - mn) * (g >= mx ? 1.0f : pull), mn + (b - mn) * (b >= mx ? 1.0f : pull));
}

// ---- The film itself ----
__DEVICE__ float3 film(float3 l, float3 plain, float3 noise, float cellUm, Look k, float contrast, float depth, float punch, float warmth, float tint, float fade, float grain, float strength) {
  // light reaching each emulsion layer (5219 spectral sensitivities, balanced to neutral)
  float hr = _log2f(_fmaxf(l.x * EXPO_00 + l.y * EXPO_01 + l.z * EXPO_02, 0.00001f) / 0.18f);
  float hg = _log2f(_fmaxf(l.x * EXPO_10 + l.y * EXPO_11 + l.z * EXPO_12, 0.00001f) / 0.18f);
  float hb = _log2f(_fmaxf(l.x * EXPO_20 + l.y * EXPO_21 + l.z * EXPO_22, 0.00001f) / 0.18f);
  if (k.mono > 0.5f) { float y = 0.30f * hr + 0.52f * hg + 0.18f * hb; hr = y; hg = y; hb = y; }

  // DIR couplers: a developing layer releases inhibitor that holds back its neighbours.
  // Written as a difference, so greys are untouched and only colour separation grows.
  float s = k.slope;
  float dr = negCurve(hr, s), dg = negCurve(hg, s), db = negCurve(hb, s);
  float q = depth * 3.3219f;
  float er = hr - q * (k.gr * (dg - dr) + k.br * (db - dr));
  float eg = hg - q * (k.rg * (dr - dg) + k.bg * (db - dg));
  float eb = hb - q * (k.rb * (dr - db) + k.gb * (dg - db));
  float3 e = primaryLean(er, eg, eb, _clampf(punch * k.punch, 0.0f, 1.0f));
  er = e.x; eg = e.y; eb = e.z;
  dr = negCurve(er, s); dg = negCurve(eg, s); db = negCurve(eb, s);

  if (grain > 0.0f) {
    float mono = (noise.x + noise.y + noise.z) * 0.57735f;
    float3 n = k.mono > 0.5f ? make_float3(mono, mono, mono) : noise;
    dr += n.x * grainSigma(dr, 0.0075f, cellUm) * grain;
    dg += n.y * grainSigma(dg, 0.0080f, cellUm) * grain;
    db += n.z * grainSigma(db, 0.0130f, cellUm) * grain;
  }

  // Print: more negative density means less light on the print stock. Colour head shifts printer lights.
  float mid = negCurve(0.0f, s);
  float g = k.printGamma * contrast;
  float cr = printCurve(mid - dr - 0.060f * warmth - 0.03f * tint + k.lightR, g * k.gammaR, k.aim);
  float cg = printCurve(mid - dg + 0.045f * tint + k.lightG, g, k.aim);
  float cb = printCurve(mid - db + 0.075f * warmth - 0.03f * tint + k.lightB, g * k.gammaB, k.aim);

  // Shine light through the three print dyes, one wavelength band at a time (Beer-Lambert)
  float r = 0.0f, gg = 0.0f, b = 0.0f;
  for (int i = 0; i < 16; i++) {
    float t = _powf(10.0f, -(cr * DYE_C[i] + cg * DYE_M[i] + cb * DYE_Y[i]));
    r += t * VIEW_R[i]; gg += t * VIEW_G[i]; b += t * VIEW_B[i];
  }
  // Print dyes reach colours a screen cannot show. Roll off softly instead of clipping, to keep texture.
  float top = _fmaxf(0.00001f, _fmaxf(r, _fmaxf(gg, b)));
  r = compress1(r, top, 0.97f); gg = compress1(gg, top, 0.97f); b = compress1(b, top, 0.97f);
  if (k.mono > 0.5f) { float y = 0.2126f * r + 0.7152f * gg + 0.0722f * b; r = y * k.toneR; gg = y; b = y * k.toneB; }
  float f = 0.06f * (fade + k.fade);
  r = f * 1.05f + (1.0f - f * 1.05f) * _clampf(r, 0.0f, 1.0f);
  gg = f + (1.0f - f) * _clampf(gg, 0.0f, 1.0f);
  b = f * 0.95f + (1.0f - f * 0.95f) * _clampf(b, 0.0f, 1.0f);
  // strength blends towards the plain, ungraded picture
  float a = 1.0f / 2.2f;
  r = _powf(r, a); gg = _powf(gg, a); b = _powf(b, a);
  float pr = _powf(_clampf(plain.x, 0.0f, 1.0f), a), pg = _powf(_clampf(plain.y, 0.0f, 1.0f), a), pb = _powf(_clampf(plain.z, 0.0f, 1.0f), a);
  return make_float3(pr + (r - pr) * strength, pg + (gg - pg) * strength, pb + (b - pb) * strength);
}

// ---- Output colour space ----
// film() ends as a finished Rec.709 picture. Display spaces just re-express it. Log working spaces will be
// tone mapped again later by the host, so highlights are first opened up with the same curve restore() uses.
__DEVICE__ float encode1(float x, int o) {
  if (o < 3) return _powf(_fmaxf(x, 0.0f), 1.0f / 2.2f);
  if (o == 3) return x > 0.0078125f ? (_log2f(x) + 9.72f) / 17.52f : 10.5402377417f * x + 0.0729055342f;       // ACEScct
  return x > 0.00262409f ? (_log2f(x + 0.0075f) + 7.0f) * 0.07329248f : x * 10.44426855f;                      // DaVinci Intermediate
}
__DEVICE__ float3 toOutput(float3 c, int o) {
  if (o == 0) return c;
  float3 l = make_float3(_powf(_fmaxf(c.x, 0.0f), 2.2f), _powf(_fmaxf(c.y, 0.0f), 2.2f), _powf(_fmaxf(c.z, 0.0f), 2.2f));
  if (o >= 3) l = restore(l, 0);
  float3 m = gamutOut(l.x, l.y, l.z, o);
  return make_float3(encode1(m.x, o), encode1(m.y, o), encode1(m.z, o));
}
