#include "png_utils.h"

uint32_t *load_png(const char *filepath, uint32_t *width, uint32_t *height) {
    // Pass 0 to spng_ctx_new to initialize a decoder context
    spng_ctx *ctx = spng_ctx_new(0);
    if (ctx == NULL) {
        fprintf(stderr, "Error: failed to create spng context\n");
        return NULL;
    }

    FILE *fp = fopen(filepath, "rb");
    if (fp == NULL) {
        fprintf(stderr, "Error: failed to open %s for reading\n", filepath);
        spng_ctx_free(ctx);
        return NULL;
    }

    spng_set_png_file(ctx, fp);

    struct spng_ihdr image_header = {0};
    int ret = spng_get_ihdr(ctx, &image_header);
    if (ret != 0) {
        fprintf(stderr, "Error getting image header: %s\n", spng_strerror(ret));
        goto cleanup;
    }

    size_t image_size = 0;
    ret = spng_decoded_image_size(ctx, SPNG_FMT_RGBA8, &image_size);
    if (ret != 0) {
        fprintf(stderr, "Error calculating decoded image size: %s\n", spng_strerror(ret));
        goto cleanup;
    }

    uint32_t *image_data = NULL;
    image_data = malloc(image_size);
    if (image_data == NULL) {
        fprintf(stderr, "Error: failed to allocate memory for image data\n");
        goto cleanup;
    }

    ret = spng_decode_image(ctx, image_data, image_size, SPNG_FMT_RGBA8, 0);
    if (ret != 0) {
        fprintf(stderr, "Error decoding image: %s\n", spng_strerror(ret));
        free(image_data);
        image_data = NULL;
        goto cleanup;
    }

    *width = image_header.width;
    *height = image_header.height;

cleanup:
    fclose(fp);
    spng_ctx_free(ctx);
    return image_data;
}

int save_png(const uint32_t *image_data, uint32_t width, uint32_t height, const char *filepath) {
    spng_ctx *ctx = spng_ctx_new(SPNG_CTX_ENCODER);
    if (ctx == NULL) {
        fprintf(stderr, "Error: failed to create spng context\n");
        return 1;
    }

    FILE *fp = fopen(filepath, "wb");
    if (fp == NULL) {
        fprintf(stderr, "Error: failed to open %s for writing\n", filepath);
        spng_ctx_free(ctx);
        return 1;
    }

    spng_set_png_file(ctx, fp);

    struct spng_ihdr image_header = {0};
    image_header.width = width;
    image_header.height = height;
    image_header.bit_depth = 8;
    image_header.color_type = SPNG_COLOR_TYPE_TRUECOLOR_ALPHA;

    int ret = spng_set_ihdr(ctx, &image_header);
    if (ret != 0) {
        fprintf(stderr, "Error setting image header: %s\n", spng_strerror(ret));
        goto cleanup;
    }

    size_t image_size = width * height * sizeof(uint32_t);
    ret = spng_encode_image(ctx, image_data, image_size, SPNG_FMT_PNG, SPNG_ENCODE_FINALIZE);
    
    if (ret != 0) {
        fprintf(stderr, "Error encoding image: %s\n", spng_strerror(ret));
    }

 cleanup:
    fclose(fp);
    spng_ctx_free(ctx);
    return ret;
}
