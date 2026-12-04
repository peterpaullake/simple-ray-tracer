#include "texture.h"

int populate_texture_from_png(const char *filepath, texture_s *texture) {
    uint32_t *raw_image_data = load_png(filepath, &texture->width, &texture->height);
    if (!raw_image_data) {
        return 1;
    }
    texture->n_channels = 4;
    texture->data =
        malloc(texture->width * texture->height * texture->n_channels * sizeof(float));

    if (!texture->data) {
        free(raw_image_data);
        return 1;
    }

    for (unsigned row = 0; row < texture->height; row++) {
        for (unsigned col = 0; col < texture->width; col++) {
            uint32_t raw_pixel_value = raw_image_data[row * texture->width + col];
            uint8_t ru, gu, bu, au;
            unpack_color(raw_pixel_value, &ru, &gu, &bu, &au);
            float rf, gf, bf, af;
            rf = (float) ru / 255.0f;
            gf = (float) gu / 255.0f;
            bf = (float) bu / 255.0f;
            af = (float) au / 255.0f;
            texture->data[4 * (row * texture->width + col) + 0] = rf;
            texture->data[4 * (row * texture->width + col) + 1] = gf;
            texture->data[4 * (row * texture->width + col) + 2] = bf;
            texture->data[4 * (row * texture->width + col) + 3] = af;
        }
    }

    free(raw_image_data);
    return 0;
}

void free_texture(const texture_s *texture) {
    free(texture->data);
}

#define _CLAMP(v, vmin, vmax)                   \
    do {                                        \
        if (v < vmin) {                         \
            v = vmin;                           \
        } else if (v > vmax) {                  \
            v = vmax;                           \
        }                                       \
    } while (0)

float sample_texture(const texture_s *texture, int px, int py, unsigned channel) {
    _CLAMP(px, 0, texture->width - 1);
    _CLAMP(py, 0, texture->height - 1);

    unsigned row = texture->height - 1 - py;
    unsigned col = px;

    return texture->data[4 * (row * texture->width + col) + channel];
}

float sample_texture_nearest(const texture_s *texture, float u, float v, unsigned channel) {
    // Convert u and v to continuous pixel positions
    float px = (float) texture->width * u - 0.5f;
    float py = (float) texture->height * v - 0.5f;

    // Sample from the nearest pixel
    return sample_texture(texture, (int) roundf(px), (int) roundf(py), channel);
}

float sample_texture_bilinear(const texture_s *texture, float u, float v, unsigned channel) {
    // Convert u and v to continuous pixel positions
    float px = (float) texture->width * u - 0.5f;
    float py = (float) texture->height * v - 0.5f;

    // Get the exact integer positions of the nearest neighboring pixels
    int px_left = (int) floorf(px);
    int px_right = (int) ceilf(px);
    int py_below = (int) floorf(py);
    int py_above = (int) ceilf(py);

    _CLAMP(px_left, 0, texture->width - 1);
    _CLAMP(px_right, 0, texture->width -1);
    _CLAMP(py_below, 0, texture->height - 1);
    _CLAMP(py_above, 0, texture->height - 1);

    // Sample the texture values at the neighboring pixels
    float value_below_left = sample_texture(texture, px_left, py_below, channel);
    float value_below_right = sample_texture(texture, px_right, py_below, channel);
    float value_above_left = sample_texture(texture, px_left, py_above, channel);
    float value_above_right = sample_texture(texture, px_right, py_above, channel);

    float value_below;
    float value_above;
    if (px_left == px_right) {
        // The same neighboring x-position is sampled, for example
        // in the case where (u, v) lies exactly on a pixel
        // position or is at the left/right edge of the texture
        value_below = value_below_left;
        value_above = value_above_left;
    } else {
        // Do linear interpolation in the x-direction
        float mix_x = px - (float) px_left;
        value_below = (1.0f - mix_x) * value_below_left + mix_x * value_below_right;
        value_above = (1.0f - mix_x) * value_above_left + mix_x * value_above_right;
    }

    float value;
    if (py_below == py_above) {
        // Analogous to above
        value = value_below;
    } else {
        // Do linear interpolation in the y-direction
        float mix_y = py - py_below;
        value = (1.0f - mix_y) * value_below + mix_y * value_above;
    }

    return value;
}
