# OpenEmulation for Premiere

**Status: version 0.5 works in Premiere Pro 2026 on Windows with an NVIDIA card. Other setups are untested.**

| Defaults (halation and grain) | Processor (Ryzen 7 5800X) | Graphics card (RTX 5070), effect only |
|---|---|---|
| 1080p | 108 ms per frame | 0.23 ms |
| 4K | 447 ms per frame | 0.96 ms |

The graphics card times leave out decoding and Premiere's own work. Color matches between the two to within 0.001 of an 8-bit level (0.07 in 16-bit float frames). Grain has the same strength, but a few specks can fall differently.

The graphics card is used when the project renderer is **Mercury Playback Engine GPU Acceleration (CUDA)**. With any other renderer, or if anything looks unexpected, the plugin declines and Premiere uses the processor version. To force that, set the environment variable `OPENEMULATION_NO_GPU=1`. A short technical log of what was used is written to `%TEMP%\OpenEmulation.log`: control settings and frame sizes, no file names.

## Installing
Close Premiere, copy `OpenEmulation.aex` from the release into `C:\Program Files\Adobe\Common\Plug-ins\7.0\MediaCore` (needs administrator rights), then open Premiere. It appears under Effects > Video Effects > OpenEmulation. To remove it, delete that file. Windows and a processor with AVX2 are required.

## Where it goes in your chain
1. Convert the footage first (Lumetri, input LUT or Premiere's color management).
2. Add OpenEmulation **after** that conversion.
3. Set **Input** to the space the footage is in *at that point*.
4. Leave **Output** on Auto. It returns the picture in the space it came in. Pick a space yourself only if the next step expects something else.

| Your setup | Input | Output |
|---|---|---|
| Footage converted to Rec.709, Rec.709 sequence (recommended) | Rec.709 | Rec.709 |
| Wide-gamut (ACEScct) sequence | ACEScct | ACEScct |

Log footage straight from the camera has to be converted first. The effect does not do that for you.

Inputs: Rec.709, SDR Rec.2020, Display P3, ACEScct, DaVinci Intermediate. New inputs go at the end of the menu, because saved projects store the position.
Projects saved with 0.4 or earlier: check Input, the positions have changed. Leftover camera choices beyond the end of the menu are treated as Rec.709.
The engine, the browser app and the Resolve version still decode camera logs, including an approximation of Sony's LC-709 Type A LUT fitted to its behaviour (no Sony data included; `node lut_test.mjs <your copy of the LUT>` compares the two).
Outputs: Rec.709, SDR Rec.2020, Display P3, ACEScct, DaVinci Intermediate. HDR (PQ, HLG) is not supported yet.

ACEScct output is an approximation. Premiere tone maps that space again at the end, and Adobe doesn't publish the curve, so the picture can differ from the Rec.709 version.
The Premiere Pro C++ SDK can report a sequence's working color space (`GetWorkingColorSpace`), so an automatic Input is possible later. For now Input is a menu. What Premiere hands a plugin in a wide-gamut sequence still has to be checked in Premiere itself.

## Building
1. Download the After Effects SDK for Windows from Adobe and unzip it. Don't publish it with this project.
2. Set `AESDK` to its `Examples` folder. Keep that path short, or the compiler hits Windows' 260 character limit. Without `AESDK`, the script looks in `premiere/sdk`.
3. Do the same for the Premiere Pro C++ SDK and set `PRSDK` to its `Examples` folder.
4. `node build.mjs` in the project root regenerates `engine.generated.h`.
5. Run `build-gpu.bat` once (see below), then `build-plugin.bat`. It makes `build/OpenEmulation.aex` and `build/host_test.exe`, which loads the plugin and renders a frame, and `build/gpu_host_test.exe`, which does the same on the graphics card (Visual Studio 2022, C++ tools).

`build-test.bat` compiles only the engine and its command line tests. `node camera_test.mjs` then checks the nine added camera inputs against published values.

`build-gpu.bat` compiles `oe_gpu.cu` with NVIDIA's NVRTC (CUDA 12.8), embeds the result in `oe_gpu_ptx.generated.h`, and builds `gpu_test.exe`. Run `gpu_test in.raw w h` to compare both renderers, and add `control` to check that the comparison catches deliberate errors. Users only need the NVIDIA driver.
