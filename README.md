# OpenEmulation

Free, open source film emulation for Premiere Pro. It models the way film works (negative, color couplers, grain, halation, print stock and dyes) instead of applying a fixed LUT. MIT licensed.

- **8 looks:** Cinema, Crimson, Golden, Night Drive, Portrait, Chrome, Faded, Silver
- **Color:** exposure, contrast, color depth, primary punch, warmth, tint, fade
- **Film:** halation, bloom and grain, sized for Super 8, 16mm, 35mm or 65mm
- **Fast on NVIDIA cards:** about 1 to 3 ms of effect time per 4K frame on an RTX 5070

## Before and after
| Rec.709 | With OpenEmulation |
|---|---|
| ![Woman with flowers in her hair among green leaves, Rec.709](docs/images/garden-before.jpg) | ![Woman with flowers in her hair among green leaves, with OpenEmulation](docs/images/garden-after.jpg) |
| ![Fans waving flags at a night rugby match, Rec.709](docs/images/stadium-before.jpg) | ![Fans waving flags at a night rugby match, with OpenEmulation](docs/images/stadium-after.jpg) |
| ![Woman with a red umbrella in a flower meadow, Rec.709](docs/images/umbrella-before.jpg) | ![Woman with a red umbrella in a flower meadow, with OpenEmulation](docs/images/umbrella-after.jpg) |
| ![Man in a blue and yellow jacket by a canal, Rec.709](docs/images/jacket-before.jpg) | ![Man in a blue and yellow jacket by a canal, with OpenEmulation](docs/images/jacket-after.jpg) |

Every "after" uses the plugin's default settings (Crimson look, 35mm). Click a picture for the 2560x1440 version. [How these were made, and credits](docs/images/CREDITS.md).

## Why the color looks like film: dye density
A digital screen makes color by adding light. A film print starts with white light and takes color away, using layers of cyan, magenta and yellow dye. That difference is a big part of the film look, so OpenEmulation models the dyes themselves.

![Density curves of the three print dyes, and red, green and blue getting deeper and darker as dye is added](docs/images/dye-density.svg)

- **Rich colors get darker, not brighter.** More dye blocks more light. In the model, a red with four times the dye (0.5 to 2.0) goes from passing 48% of the light to 12%, and gets deeper as it does. A plain saturation slider does not do this.
- **Dyes are not clean filters.** Each one also blocks some light meant for the other two. That overlap bends hues and gives film its own color separation.
- **It is calculated by wavelength.** For every pixel, the plugin shines light through the three dyes at 16 wavelengths using the Beer-Lambert law, `light = 10^-(C + M + Y)`, where C, M and Y are the dye densities at that wavelength. The result is then converted to what the eye sees with the CIE 1931 color matching functions.

The dye curves were read by eye from Kodak's published data for its 2383 print film, so they are close, not lab measurements. "Primary punch" is a creative control on top; set it to 0 for the film model without it. The full model, its approximations and its sources are in [SCIENCE.md](SCIENCE.md).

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
