# Picture credits

These pictures are not covered by the project's MIT license. They keep the licenses below.

| Pictures | Source | License |
|---|---|---|
| `cover-fair` | [Mixkit](https://mixkit.co/free-stock-video/woman-walking-in-front-of-mechanical-rides-714/) | [Mixkit Stock Video Free License](https://mixkit.co/license/#videoFree) |
| `jacket` | *Tears of Steel* original footage. (CC) Blender Foundation, [mango.blender.org](https://mango.blender.org) | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) |
| `garden`, `looks` | [Rafael Nicida on Pexels](https://www.pexels.com/video/4k-slog-3-15725202/) | [Pexels License](https://www.pexels.com/license/) |
| `umbrella` | [Imad Clicks on Pexels](https://www.pexels.com/video/sony-slog-3-footage-free-download-for-color-grading-16270535/) | [Pexels License](https://www.pexels.com/license/) |
| `stadium` | [Magda Ehlers on Pexels](https://www.pexels.com/video/exciting-rugby-match-night-crowd-scene-32469704/) | [Pexels License](https://www.pexels.com/license/) |

The people, teams, sponsors, film makers and companies shown or named here do not endorse this project. Logos and trademarks belong to their owners.

## How the "before" pictures were made
Each one is the footage in Rec.709, which is what the plugin expects.

| Pictures | Footage | Conversion to Rec.709 |
|---|---|---|
| `garden`, `umbrella` | Published as S-Log3 video, 8-bit 3840x2160. The color gamut is not stated, so S-Gamut3.Cine was assumed | Sony LC-709 Type A LUT |
| `jacket` | Ungraded 4096x2160 camera frame, published as linear OpenEXR rather than log | Encoded to 10-bit S-Log3 / S-Gamut3.Cine, then the same LUT |
| `stadium`, `cover-fair` | Published as finished Rec.709 video, 3840x2160 | None needed |

Exposure was corrected before the LUT on two shots, for both the before and the after: `garden` +1 stop, `umbrella` -1.6 stops. There was no other grading.

## How the "after" pictures were made
The "before" picture was run through the OpenEmulation plugin (0.5, or 0.6 for `cover-fair`) at 3840x2160 with its default settings. All finished pictures were scaled to 2560x1440, and the 4096-wide `jacket` frame was first cropped to 16:9.

The `jacket` picture is *Tears of Steel* frame `05_1a_00789`.

`cover-fair` puts a before and an after of the same frame side by side, cropped, with a split, darkening behind the text, and text added. `looks` is the `garden` frame rendered with each look at the same halation and grain, cropped, with labels added.

`logo.svg`, `logo-white.svg` and `dye-density.svg` were made for this project and are MIT licensed.

The badges in `buttons/` were made for this project. The Premiere Pro, Apple and Windows icons come from [Simple Icons](https://github.com/simple-icons/simple-icons) and are trademarks of Adobe, Apple and Microsoft, used only to show compatibility. The other icons are [GitHub Octicons](https://github.com/primer/octicons) (MIT, copyright GitHub Inc.). Text in `cover-fair`, `looks` and the badges is set in [Host Grotesk](https://github.com/google/fonts/tree/main/ofl/hostgrotesk) (SIL Open Font License 1.1).
