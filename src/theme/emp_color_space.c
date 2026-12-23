/* Converts a color of a theme file into sRGB. */

#include "theme_file_private.h"

#include <math.h>

static const double degrees = 3.14159265358979323846 / 180.0;

static double add_gamma(double linear)
{
    return linear <= 0.0031308 ? 12.92 * linear : 1.055 * pow(linear, 1.0 / 2.4) - 0.055;
}

/* The matrices are those of Björn Ottosson, "A perceptual color space for image processing". */
static void oklab_to_linear(const double lab[3], double rgb[3])
{
    const double long_root = lab[0] + 0.3963377774 * lab[1] + 0.2158037573 * lab[2];
    const double medium_root = lab[0] - 0.1055613458 * lab[1] - 0.0638541728 * lab[2];
    const double short_root = lab[0] - 0.0894841775 * lab[1] - 1.2914855480 * lab[2];
    const double l = long_root * long_root * long_root;
    const double m = medium_root * medium_root * medium_root;
    const double s = short_root * short_root * short_root;
    rgb[0] = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s;
    rgb[1] = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s;
    rgb[2] = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s;
}

/* The formula of CSS Color Module Level 4 */
static void hsl_to_srgb(const double hsl[3], double rgb[3])
{
    static const double offsets[3] = {0.0, 8.0, 4.0};
    const double lightness = hsl[2] / 100.0;
    const double chroma = hsl[1] / 100.0 * fmin(lightness, 1.0 - lightness);
    for (size_t i = 0; i < 3U; i++) {
        const double k = fmod(offsets[i] + hsl[0] / 30.0, 12.0);
        rgb[i] = lightness - chroma * fmax(-1.0, fmin(fmin(k - 3.0, 9.0 - k), 1.0));
    }
}

static uint32_t channel(double value)
{
    return (uint32_t)(fmax(0.0, fmin(value, 1.0)) * 255.0 + 0.5);
}

uint32_t emp_color_space_rgb(emp_color_space_t space, const double components[3])
{
    double rgb[3] = {components[0], components[1], components[2]};
    if (space == EMP_COLOR_SPACE_HSL) {
        hsl_to_srgb(components, rgb);
    } else if (space == EMP_COLOR_SPACE_OKLAB) {
        oklab_to_linear(components, rgb);
    } else if (space == EMP_COLOR_SPACE_OKLCH) {
        const double hue = components[2] * degrees;
        const double lab[3] = {components[0], components[1] * cos(hue), components[1] * sin(hue)};
        oklab_to_linear(lab, rgb);
    }
    const bool is_linear = space != EMP_COLOR_SPACE_SRGB && space != EMP_COLOR_SPACE_HSL;
    for (size_t i = 0; i < 3U && is_linear; i++) {
        rgb[i] = add_gamma(rgb[i]);
    }
    return channel(rgb[0]) << 16U | channel(rgb[1]) << 8U | channel(rgb[2]);
}
