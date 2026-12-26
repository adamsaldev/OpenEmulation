# How the film model works

1. **Decode.** Camera log to linear light, converted to Rec.709 primaries. Published formulas; each returns 0.180 for its documented mid grey.
2. **Layer exposure.** Scene RGB becomes light absorbed by the red, green and blue sensitive layers, integrating 5219 spectral sensitivities under 3200 K light.
3. **Halation and bloom.** Bright light scatters off the film base and re-exposes the emulsion. A Gaussian (130 micron sigma on the film) is added in linear light, 30:3:1 across red, green and blue.
4. **Negative.** Density against log exposure: a toe, a straight line and a shoulder shaped after the 5219 curves (about 0.16 density per stop).
5. **DIR couplers.** A developing layer releases inhibitor that restrains its neighbours. Greys stay grey and color separation increases. "Color depth" scales this.
   **Primary lean** (creative, not film data): dye overlap makes pure hues drift, blue to cyan and red to orange. This stage pulls strong colors back towards their primary. Greys are untouched; greens, skin hues and pale colors move much less. Set "Primary punch" to 0 to remove it.
6. **Grain.** Noise in the negative's density. Strength follows binomial statistics, p(1-p), and Selwyn's law for sampling area. The base level is close to Kodak's rms granularity at 48 microns. Film format sets how large a grain is in the frame.
7. **Print.** The negative exposes a print stock with a logistic curve after 2383 (maximum density about 4.1). "Warmth" and "Tint" shift printer lights.
8. **Projection.** Light passes through the cyan, magenta and yellow print dyes at 16 wavelengths (Beer-Lambert), then through CIE 1931 observer functions to Rec.709.

## Approximations
- Curves were read by eye from Kodak's graphs, not measured from film.
- The three negative curves share one slope, assuming the lab balanced the print.
- The negative's orange mask is assumed to cancel its unwanted dye absorption.
- DIR strengths, halation strength and the looks were set by judgement. Kodak does not publish coupler strengths.
- Mid grey prints at density 0.80 instead of the lab aim of about 1.0, because screens are viewed in brighter rooms than cinemas.
- Dye amounts were adjusted (0.99, 1.00, 1.10) so equal densities look neutral under D65.

## Sources
- Kodak TI2647, VISION3 500T 5219: https://juneleung.github.io/filmdoc/Kodak/CrNeg/5219-Vision3-500T-tech.pdf
- Kodak TI2397, VISION Color Print Film 2383: https://juneleung.github.io/filmdoc/Kodak/Print/2383_ti2397.pdf
- Kodak LAD aims for 2383: https://www.kodak.com/content/products-brochures/Film/LAD-for-KODAK-VISION-Color-Print-Film-H-61b.pdf
- Wyman, Sloan and Shirley (2013), analytic fits to the CIE color matching functions
- Newson, Delon and Galerne (2017), stochastic film grain (background; this uses a faster statistical version): https://www.ipol.im/pub/art/2017/192
- Spektrafilm by Andrea Volpato, for the overall physical approach. It is GPL; no code or data from it is used here: https://github.com/andreavolpato/spektrafilm
