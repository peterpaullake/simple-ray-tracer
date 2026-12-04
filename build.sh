#!/usr/bin/env bash

# Generate an .s file containing the relative offset of each
# member of each C struct to be used by the assembly code
# -O0: no optimization
# -S: stop after compilation
gcc -O0 \
    -S \
    -Isrc/headers \
    src/asm/asm_offsets.c \
    -o asm_offsets.s

# Scrape the resulting .s file to generate a header
# file with a `#define` for each offset. Vibe coded.
sed -ne \
    's/^[[:space:]]*\.ascii "->\([A-Za-z0-9_]*\) \([0-9]*\)".*/#define \1 \2/p' \
    asm_offsets.s > src/asm/asm_offsets.h

# Remove the intermediate .s file
rm -f asm_offsets.s

# -lm: include math library
# -lz: include zlib library for libspng
gcc src/C/main.c \
    src/C/color.c \
    src/C/filters.c \
    src/C/multithreading.c \
    src/C/png_utils.c \
    src/C/random.c \
    src/C/ray.c \
    src/C/render.c \
    src/C/scene.c \
    src/C/scene_utils.c \
    src/C/texture.c \
    src/asm/vector.S \
    src/C/vector.c \
    src/external/spng/spng.o \
    -Isrc/headers \
    -Isrc/external \
    -Wall \
    -lm \
    -lz \
    -o simple-ray-tracer
