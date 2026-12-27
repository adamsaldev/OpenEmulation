<p align="center">
  <img src="docs/images/cover-football.jpg" alt="OpenEmulation: film emulation for Premiere Pro, free and open source. Football players celebrating with arms spread wide, split between plain Rec.709 and with OpenEmulation.">
</p>

<p align="center">
  <a href="https://github.com/adamsaldev/OpenEmulation/releases/download/v0.6/OpenEmulation-0.6-macOS.pkg"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/buttons/get-macos-dark.svg"><img src="docs/images/buttons/get-macos-light.svg" alt="Download OpenEmulation 0.6 for macOS"></picture></a>
  <a href="https://github.com/adamsaldev/OpenEmulation/releases/download/v0.6/OpenEmulation-0.6-Windows.zip"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/buttons/get-windows-dark.svg"><img src="docs/images/buttons/get-windows-light.svg" alt="Download OpenEmulation 0.6 for Windows"></picture></a>
</p>

<p align="center">
  <picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/buttons/badge-premiere-dark.svg"><img src="docs/images/buttons/badge-premiere-light.svg" alt="Premiere Pro 2026"></picture>
  <picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/buttons/badge-platforms-dark.svg"><img src="docs/images/buttons/badge-platforms-light.svg" alt="macOS and Windows"></picture>
  <a href="LICENSE"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/buttons/badge-license-dark.svg"><img src="docs/images/buttons/badge-license-light.svg" alt="MIT License"></picture></a>
  <picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/buttons/badge-status-dark.svg"><img src="docs/images/buttons/badge-status-light.svg" alt="Pre-release"></picture>
</p>

<p align="center">
  <a href="#before-and-after">Before and after</a> ·
  <a href="#eight-looks">Looks</a> ·
  <a href="#install">Install</a> ·
  <a href="#use">Use</a> ·
  <a href="#the-science-dye-density">Science</a> ·
  <a href="#compatibility">Compatibility</a>
</p>

OpenEmulation is a free film emulation plugin for Premiere Pro on macOS and Windows. It gives digital footage the color, grain and glow of a film print. It does not apply a fixed LUT. It models the film itself: negative, color couplers, grain, halation, print stock and dyes.

<table>
  <tr>
    <td width="33%" valign="top"><h3>Real film model</h3>Every pixel passes through a film negative, then a print, then light shining through three dyes.</td>
    <td width="33%" valign="top"><h3>Halation and grain</h3>Highlights glow red the way film does. Grain is sized for Super 8, 16mm, 35mm or 65mm.</td>
    <td width="33%" valign="top"><h3>Runs on your graphics card</h3>Metal on Mac. CUDA and OpenCL on Windows, for NVIDIA, AMD and Intel. No supported card? It uses the processor.</td>
  </tr>
</table>

## Before and after
<table>
  <tr><th width="50%">Rec.709</th><th width="50%">With OpenEmulation</th></tr>
  <tr>
    <td width="50%"><img src="docs/images/football-lopro-before.jpg" width="100%" alt="Flag football player in red with a referee behind him, Rec.709"></td>
    <td width="50%"><img src="docs/images/football-lopro-after.jpg" width="100%" alt="Flag football player in red with a referee behind him, with OpenEmulation"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/football-heritage-before.jpg" width="100%" alt="Six football players in black and yellow on a green field, Rec.709"></td>
    <td width="50%"><img src="docs/images/football-heritage-after.jpg" width="100%" alt="Six football players in black and yellow on a green field, with OpenEmulation"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/football-smoke-before.jpg" width="100%" alt="Football player in navy and gold running out through smoke, Rec.709"></td>
    <td width="50%"><img src="docs/images/football-smoke-after.jpg" width="100%" alt="Football player in navy and gold running out through smoke, with OpenEmulation"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/football-mascot-before.jpg" width="100%" alt="Panther mascot under stadium lights at night, Rec.709"></td>
    <td width="50%"><img src="docs/images/football-mascot-after.jpg" width="100%" alt="Panther mascot under stadium lights at night, with OpenEmulation"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/football-celebrate-before.jpg" width="100%" alt="Football players celebrating with arms spread wide, Rec.709"></td>
    <td width="50%"><img src="docs/images/football-celebrate-after.jpg" width="100%" alt="Football players celebrating with arms spread wide, with OpenEmulation"></td>
  </tr>
</table>

<p align="center"><sub>Click a picture to see it larger. <a href="docs/images/CREDITS.md">Picture credits</a>.</sub></p>

## Eight looks
<p align="center"><img src="docs/images/looks.jpg" alt="The same portrait in eight looks: Cinema, Crimson, Golden, Night Drive, Portrait, Chrome, Faded and Silver"></p>

Start with a look, then shape it:

| Color | Film |
|---|---|
| Exposure, contrast, fade | Halation and bloom |
| Color depth, primary punch | Grain |
| Warmth, tint | Film format, from Super 8 to 65mm |

## Install
### macOS
1. [Download OpenEmulation 0.6 for macOS](https://github.com/adamsaldev/OpenEmulation/releases/download/v0.6/OpenEmulation-0.6-macOS.pkg) and close Premiere.
2. Double-click the file. macOS will say it can't check it, because the installer isn't signed with a paid Apple developer account.
3. Open **System Settings > Privacy & Security**, scroll down and click **Open Anyway**. Then follow the installer.
4. Open Premiere.

One installer covers Apple silicon and Intel Macs, macOS 12 or later. To uninstall, close Premiere and delete `OpenEmulation.plugin` from `/Library/Application Support/Adobe/Common/Plug-ins/7.0/MediaCore`.

### Windows
1. [Download OpenEmulation 0.6 for Windows](https://github.com/adamsaldev/OpenEmulation/releases/download/v0.6/OpenEmulation-0.6-Windows.zip) and unzip it.
2. Close Premiere.
3. Copy `OpenEmulation.aex` into `C:\Program Files\Adobe\Common\Plug-ins\7.0\MediaCore` and approve the administrator prompt.
4. Open Premiere.

To uninstall, close Premiere and delete that file.

On both, the effect is under **Effects > Video Effects > OpenEmulation**. For fast playback, choose **GPU Acceleration** in **File > Project Settings > General**.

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
| Setup | Renders with | Tested so far |
|---|---|---|
| Windows, NVIDIA | CUDA | 0.5 used in Premiere Pro 2026 on real 4K footage. 0.6 gives the same picture in our tests |
| Windows, AMD or Intel graphics | OpenCL | OpenCL version tested outside Premiere, on an NVIDIA card. Not yet tried on AMD or Intel |
| Mac, Apple silicon or Intel | Metal | Installer, loading and rendering tested on both kinds of Mac (macOS 15, plus 26 on Apple silicon). Not yet tried inside Premiere |
| Any other card or renderer | Processor | Same look, slower: about half a second per 4K frame on a Ryzen 7 5800X |

Every version is built from the same film model, and the colors match to within a tenth of an 8-bit step.

- **Premiere versions:** used in Premiere Pro 2026. Others are not tested, and neither is After Effects.
- **Color spaces:** Rec.709 is the tested route. ACEScct and other wide-gamut sequences are not tested in Premiere. HDR (PQ, HLG) is not supported.
- **Processor:** on Windows it needs AVX2, which most computers since about 2015 have.
- **Privacy:** no network connections. A short technical log with control settings and frame sizes is written to `%TEMP%\OpenEmulation.log` on Windows and `~/Library/Logs/OpenEmulation.log` on Mac. It helps when reporting a problem.

Tried it on a setup that isn't tested yet? [Tell us how it went](https://github.com/adamsaldev/OpenEmulation/issues).

<details>
<summary><b>Browser version and DaVinci Resolve</b></summary>

- `dist/index.html`: a browser version for photos and video previews. Open it in Chrome, Edge or Firefox. Files stay on your computer. It can save a PNG or a `.cube` LUT (color only, no halation or grain).
- `dist/OpenEmulation.dctl`: an effect for DaVinci Resolve Studio. **Experimental:** it has not been run inside Resolve yet.

These two can also decode camera log formats directly.

</details>

<details>
<summary><b>Build it yourself</b></summary>

`node build.mjs` turns `src/engine.c` into the plugin code for every renderer, the browser app and the Resolve effect. It has no dependencies. Looks are in `src/looks.mjs`. To compile the plugin, see [premiere/README.md](premiere/README.md); you need Adobe's SDKs, which are not included. The film model, its approximations and its sources are in [SCIENCE.md](SCIENCE.md).

</details>

## License
OpenEmulation is free and open source under the [MIT license](LICENSE). The pictures have [their own licenses](docs/images/CREDITS.md).

<sub>Looks other than Cinema are creative variations, not measured film stocks. Not affiliated with or endorsed by Adobe, Apple, Microsoft, Kodak, Sony, NVIDIA, AMD, Intel or Blackmagic Design. Product names belong to their owners.</sub>
