// Prints what the engine makes of raw camera values, for camera_test.mjs. Reads "input r g b" lines.
#include "oe_core.cpp"
#include <cstdio>
int main() { int s; float r, g, b; while (scanf("%d %f %f %f", &s, &r, &g, &b) == 4) { float3 l = {decode1(r, s), decode1(g, s), decode1(b, s)}, m = gamut709(l.x, l.y, l.z, s); printf("%.9g %.9g %.9g %.9g %.9g %.9g\n", l.x, l.y, l.z, m.x, m.y, m.z); } }
