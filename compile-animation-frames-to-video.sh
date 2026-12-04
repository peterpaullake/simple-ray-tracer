#!/usr/bin/env bash

# -c:v libx264: use H.264 video codec via libx264
# -pix_fmt yuv420p: use yuv420p pixel format for maximum compatibility
# -crf 18: fairly high quality (lower is better)
ffmpeg -framerate 30 \
       -pattern_type glob \
       -i 'output/full_animated/*/filtered_image.png' \
       -c:v libx264 \
       -pix_fmt yuv420p \
       -crf 18 \
       output/full_animated/full_animated.mp4

# -delay 3: 3-centisecond delay between frames
# -resize 1280x: width 1280
# -layers optimize: optimize GIF file size
magick output/full_animated/*/filtered_image.png \
       -delay 3 \
       -resize 1280x \
       -layers optimize \
       output/full_animated/full_animated.gif
