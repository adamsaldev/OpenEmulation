# OpenEmulation

Free, open source film emulation for Premiere Pro. It models the way film works (negative, color couplers, grain, halation, print stock and dyes) instead of applying a fixed LUT. MIT licensed.

- **8 looks:** Cinema, Crimson, Golden, Night Drive, Portrait, Chrome, Faded, Silver
- **Color:** exposure, contrast, color depth, primary punch, warmth, tint, fade
- **Film:** halation, bloom and grain, sized for Super 8, 16mm, 35mm or 65mm
- **Fast on NVIDIA cards:** about 1 to 3 ms of effect time per 4K frame on an RTX 5070

## Install (Windows)
1. Download `OpenEmulation-0.5-Windows.zip` from Releases and unzip it.
2. Close Premiere.
3. Copy `OpenEmulation.aex` into `C:\Program Files\Adobe\Common\Plug-ins\7.0\MediaCore` and approve the administrator prompt.
4. Open Premiere. The effect is under **Effects > Video Effects > OpenEmulation**.

To uninstall, close Premiere and delete that file.

## Use
1. **Convert your footage first**, for example to Rec.709 with your camera's LUT in Lumetri.
2. Put OpenEmulation **below** that conversion in Effect Controls.
3. Set **Input** to the space you converted to. Leave **Output** on Auto.
4. Pick a **Look**, then adjust.

Log footage straight from the camera will look wrong. Inputs are Rec.709, SDR Rec.2020, Display P3, ACEScct and DaVinci Intermediate.

## What has been tested
| Setup | Status |
|---|---|
| Premiere Pro 2026, Windows 11, NVIDIA (CUDA), Rec.709 | Used on real 4K footage |
| Other Premiere versions | Not tested |
| AMD and Intel graphics | Runs on the processor, about half a second per 4K frame. Not tested in Premiere |
| ACEScct and other wide-gamut sequences | Not tested in Premiere |
| After Effects | Not tested |
| macOS | Not available yet |
| HDR (PQ, HLG) | Not supported |

The plugin needs a processor with AVX2. It makes no network connections. It writes a short technical log to `%TEMP%\OpenEmulation.log` with control settings and frame sizes, which helps when reporting a problem.

## Also in the source
- `dist/index.html`: a browser version for photos and video previews. Open it in Chrome, Edge or Firefox. Files stay on your computer. It can save a PNG or a `.cube` LUT (color only, no halation or grain).
- `dist/OpenEmulation.dctl`: an effect for DaVinci Resolve Studio. **Experimental:** it has not been run inside Resolve yet.

These two can also decode camera log formats directly.

## Developing
`node build.mjs` turns `src/engine.c` into the plugin code, the browser app and the Resolve effect. It has no dependencies. Looks are in `src/looks.mjs`. To compile the plugin, see [premiere/README.md](premiere/README.md); you need Adobe's SDKs, which are not included. The film model, its approximations and its sources are in [SCIENCE.md](SCIENCE.md).

Looks other than Cinema are creative variations, not measured film stocks. Not affiliated with or endorsed by Adobe, Kodak, Sony, NVIDIA or Blackmagic Design. Product names belong to their owners.
