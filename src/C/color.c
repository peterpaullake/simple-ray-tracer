#include "color.h"

void color_to_float4_array(const color3f_s *color, float *x) {
    x[0] = color->r;
    x[1] = color->g;
    x[2] = color->b;
    x[3] = 1.0f;
}

/**
 * Packs a 32-bit RGBA color given its RGBA components.
 */
static uint32_t pack_color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha) {
    uint32_t color = 0;
    color |= red;
    color |= (green << 8);
    color |= (blue << 16);
    color |= (alpha << 24);
    return color;
}

void unpack_color(uint32_t color, uint8_t* red, uint8_t* green, uint8_t* blue, uint8_t *alpha) {
    if (red) *red = 0x000000FF & color;
    if (green) *green = (0x0000FF00 & color) >> 8;
    if (blue)* blue = (0x00FF0000 & color) >> 16;
    if (alpha) *alpha = (0xFF000000 & color) >> 24;
}

void add_colors(const color3f_s *color1, const color3f_s* color2, color3f_s *result) {
    result->r = color1->r + color2->r;
    result->g = color1->g + color2->g;
    result->b = color1->b + color2->b;
}

void float4_image_to_uint32(const float *input_image,
                            uint32_t *output_image,
                            unsigned width,
                            unsigned height) {
    for (size_t row = 0; row < height; row++) {
        for (size_t col = 0; col < width; col++) {
            size_t pixel_id = row * width + col;
            float r = input_image[4 * pixel_id + 0];
            float g = input_image[4 * pixel_id + 1];
            float b = input_image[4 * pixel_id + 2];

            if (r > 1.0f) r = 1.0f;
            if (g > 1.0f) g = 1.0f;
            if (b > 1.0f) b = 1.0f;

            uint32_t pixel_color = pack_color(r * 255, g * 255, b * 255, 255);
            output_image[pixel_id] = pixel_color;
        }
    }
}
