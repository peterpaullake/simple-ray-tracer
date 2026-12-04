#ifndef PNG_UTILS
#define PNG_UTILS

#include <stdint.h>     // for uint32_t

#include "spng/spng.h"  // for spng_decode_image and spng_encode_image

/**
 * Loads a PNG file from the disk into a 32-bit RGBA image buffer. Vibe coded.
 * 
 * @param filepath  Source file path
 * @param width     Output pointer to receive image width in pixels
 * @param height    Output pointer to receive image height in pixels
 * @return          Pointer to uint32_t array containing RGBA pixel data on success,
 *                  or NULL on failure. Caller must free() the returned pointer.
 */
uint32_t *load_png(const char *filepath, uint32_t *width, uint32_t *height);

/**
 * Saves a 32-bit RGBA image buffer to the disk as a PNG. Vibe coded.
 * 
 * @param image_data  Pointer to the uint32_t array containing pixel data
 * @param width       Image width in pixels
 * @param height      Image height in pixels
 * @param filepath    Destination file path
 * @return            0 on success, non-zero on failure
 */
int save_png(const uint32_t *image_data, uint32_t width, uint32_t height, const char *filepath);

#endif
