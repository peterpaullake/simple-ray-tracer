#ifndef COLOR_H
#define COLOR_H

#include <stddef.h>  // for size_t
#include <stdint.h>  // for uint32_t

typedef struct {
    float r;
    float g;
    float b;
} color3f_s;

void color_to_float4_array(const color3f_s *color, float *x);

/**
 * Unpacks a 32-bit RGBA color into its RGBA components.
 * Every component is optional, being ignored if set to NULL.
 */
void unpack_color(uint32_t color, uint8_t* red, uint8_t* green, uint8_t* blue, uint8_t *alpha);

void add_colors(const color3f_s *color1, const color3f_s* color2, color3f_s *result);

void float4_image_to_uint32(const float *input_image,
                            uint32_t *output_image,
                            unsigned width,
                            unsigned height);

#endif
