<p align="center">
  <img src="docs/images/hero.jpg" alt="OpenEmulation: film emulation for Premiere Pro, free and open source. A street scene split between plain Rec.709 and the film look.">
</p>

<p align="center">
  <a href="https://github.com/adamsaldev/OpenEmulation/releases/download/v0.5/OpenEmulation-0.5-Windows.zip"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/badges/download-dark.svg"><img src="docs/images/badges/download-light.svg" alt="Download OpenEmulation 0.5 for Windows"></picture></a>
</p>

<p align="center">
  <picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/badges/badge-premiere-dark.svg"><img src="docs/images/badges/badge-premiere-light.svg" alt="Premiere Pro 2026"></picture>
  <picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/badges/badge-gpu-dark.svg"><img src="docs/images/badges/badge-gpu-light.svg" alt="GPU: NVIDIA CUDA"></picture>
  <a href="LICENSE"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/badges/badge-license-dark.svg"><img src="docs/images/badges/badge-license-light.svg" alt="MIT license"></picture></a>
  <picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/badges/badge-status-dark.svg"><img src="docs/images/badges/badge-status-light.svg" alt="Status: pre-release"></picture>
</p>

<p align="center">
  <a href="#before-and-after">Before and after</a> ·
  <a href="#eight-looks">Looks</a> ·
  <a href="#install">Install</a> ·
  <a href="#use">Use</a> ·
  <a href="#the-science-dye-density">Science</a> ·
  <a href="#compatibility">Compatibility</a>
</p>

OpenEmulation gives digital footage the color, grain and glow of a film print. It does not apply a fixed LUT. It models the film itself: negative, color couplers, grain, halation, print stock and dyes.

<table>
  <tr>
    <td width="33%" valign="top"><h3>Real film model</h3>Every pixel passes through a film negative, then a print, then light shining through three dyes.</td>
    <td width="33%" valign="top"><h3>Halation and grain</h3>Highlights glow red the way film does. Grain is sized for Super 8, 16mm, 35mm or 65mm.</td>
    <td width="33%" valign="top"><h3>Fast in 4K</h3>About 1 to 3 ms of effect time per 4K frame on an RTX 5070.</td>
  </tr>
</table>

## Before and after
<table>
  <tr><th width="50%">Rec.709</th><th width="50%">With OpenEmulation</th></tr>
  <tr>
    <td width="50%"><img src="docs/images/garden-before.jpg" width="100%" alt="Woman with flowers in her hair among green leaves, Rec.709"></td>
    <td width="50%"><img src="docs/images/garden-after.jpg" width="100%" alt="Woman with flowers in her hair among green leaves, with OpenEmulation"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/stadium-before.jpg" width="100%" alt="Fans waving flags at a night rugby match, Rec.709"></td>
    <td width="50%"><img src="docs/images/stadium-after.jpg" width="100%" alt="Fans waving flags at a night rugby match, with OpenEmulation"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/umbrella-before.jpg" width="100%" alt="Woman with a red umbrella in a flower meadow, Rec.709"></td>
    <td width="50%"><img src="docs/images/umbrella-after.jpg" width="100%" alt="Woman with a red umbrella in a flower meadow, with OpenEmulation"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/jacket-before.jpg" width="100%" alt="Man in a blue and yellow jacket by a canal, Rec.709"></td>
    <td width="50%"><img src="docs/images/jacket-after.jpg" width="100%" alt="Man in a blue and yellow jacket by a canal, with OpenEmulation"></td>
  </tr>
</table>

<p align="center"><sub>Default settings: Crimson look, 35mm. Click a picture for the 2560x1440 version. <a href="docs/images/CREDITS.md">How these were made, and credits</a>.</sub></p>

## Eight looks
<p align="center"><img src="docs/images/looks.jpg" alt="The same portrait in eight looks: Cinema, Crimson, Golden, Night Drive, Portrait, Chrome, Faded and Silver"></p>

Start with a look, then shape it:

| Color | Film |
|---|---|
| Exposure, contrast, fade | Halation and bloom |
| Color depth, primary punch | Grain |
| Warmth, tint | Film format, from Super 8 to 65mm |

## Install
**Windows, Premiere Pro 2026**

1. [Download OpenEmulation 0.5](https://github.com/adamsaldev/OpenEmulation/releases/download/v0.5/OpenEmulation-0.5-Windows.zip) and unzip it.
2. Close Premiere.
3. Copy `OpenEmulation.aex` into `C:\Program Files\Adobe\Common\Plug-ins\7.0\MediaCore` and approve the administrator prompt.
4. Open Premiere. The effect is under **Effects > Video Effects > OpenEmulation**.

To uninstall, close Premiere and delete that file.

## Use
> [!IMPORTANT]
> **Convert log footage first.** Log straight from the camera will look wrong.

1. **Convert your footage first**, for example to Rec.709 with your camera's LUT in Lumetri.
2. Put OpenEmulation **below** that conversion in Effect Controls.
3. Set **Input** to the space you converted to. Leave **Output** on Auto.
4. Pick a **Look**, then adjust.

Inputs are Rec.709, SDR Rec.2020, Display P3, ACEScct and DaVinci Intermediate.

## The science: dye density
A digital screen makes color by adding light. A film print starts with white light and takes color away, using layers of cyan, magenta and yellow dye. That difference is a big part of the film look, so OpenEmulation models the dyes themselves.

![Density curves of the three print dyes, and red, green and blue getting deeper and darker as dye is added](docs/images/dye-density.svg)

- **Rich colors get darker, not brighter.** More dye blocks more light. In the model, a red with four times the dye (0.5 to 2.0) goes from passing 48% of the light to 12%, and gets deeper as it does. A plain saturation slider does not do this.
- **Dyes are not clean filters.** Each one also blocks some light meant for the other two. That overlap bends hues and gives film its own color separation.
- **It is calculated by wavelength.** For every pixel, the plugin shines light through the three dyes at 16 wavelengths using the Beer-Lambert law, `light = 10^-(C + M + Y)`, where C, M and Y are the dye densities at that wavelength. The result is then converted to what the eye sees with the CIE 1931 color matching functions.

The dye curves were read by eye from Kodak's published data for its 2383 print film, so they are close, not lab measurements. "Primary punch" is a creative control on top; set it to 0 for the film model without it. The full model, its approximations and its sources are in [SCIENCE.md](SCIENCE.md).

## Compatibility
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

<details>
<summary><b>Browser version and DaVinci Resolve</b></summary>

- `dist/index.html`: a browser version for photos and video previews. Open it in Chrome, Edge or Firefox. Files stay on your computer. It can save a PNG or a `.cube` LUT (color only, no halation or grain).
- `dist/OpenEmulation.dctl`: an effect for DaVinci Resolve Studio. **Experimental:** it has not been run inside Resolve yet.

These two can also decode camera log formats directly.

</details>

<details>
<summary><b>Build it yourself</b></summary>

`node build.mjs` turns `src/engine.c` into the plugin code, the browser app and the Resolve effect. It has no dependencies. Looks are in `src/looks.mjs`. To compile the plugin, see [premiere/README.md](premiere/README.md); you need Adobe's SDKs, which are not included. The film model, its approximations and its sources are in [SCIENCE.md](SCIENCE.md).

</details>

## License
OpenEmulation is free and open source under the [MIT license](LICENSE). The pictures have [their own licenses](docs/images/CREDITS.md).

<sub>Looks other than Cinema are creative variations, not measured film stocks. Not affiliated with or endorsed by Adobe, Kodak, Sony, NVIDIA or Blackmagic Design. Product names belong to their owners.</sub>
