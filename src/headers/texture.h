#ifndef TEXTURE_H
#define TEXTURE_H

#include <math.h>    // for roundf
#include <stdint.h>  // for uint32_t

#include "color.h"
#include "png_utils.h"

typedef struct {
    float *data;
    unsigned width;
    unsigned height;
    unsigned n_channels;
} texture_s;

int populate_texture_from_png(const char *filepath, texture_s *texture);
void free_texture(const texture_s *texture);
float sample_texture(const texture_s *texture, int px, int py, unsigned channel);

/**
 * Samples the given texture using nearest filtering where u and v
 * range from 0 to 1: (0, 0) is bottom-left and (1, 1) is top-right.
 */
float sample_texture_nearest(const texture_s *texture, float u, float v, unsigned channel);

/**
 * Samples the given texture using bilinear filtering where u and v
 * range from 0 to 1: (0, 0) is bottom-left and (1, 1) is top-right.
 */
float sample_texture_bilinear(const texture_s *texture, float u, float v, unsigned channel);

#endif
