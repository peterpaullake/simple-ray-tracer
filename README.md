# Ray tracer in C and assembly

This is a simple ray tracer project written for fun in C and partly in x86-64 assembly.

The goal is to learn the basics of ray tracing by implementing a version of [Whitted's 1980 paper](https://dl.acm.org/doi/10.1145/358876.358882), which is the main early paper on ray tracing for computer graphics. It includes reflection for shiny materials and refraction for transmissive materials, but not a realistic treatment of diffuse materials, which are approximated by [Lambertian shading](https://en.wikipedia.org/wiki/Lambertian_reflectance).

The project is done mostly in C, but I wanted to learn something about x86 assembly too, so I wrote the vector code in assembly using [x86 SIMD instructions](https://en.wikipedia.org/wiki/List_of_x86_SIMD_instructions). It could be interesting to try to write larger parts in assembly in the future.

I wanted to do almost everything by hand to maximize learning. The goal isn't to *have* a ray tracer (of course many fully featured and generally better ray tracers and renderers exist), but to learn how one works by building it. The code is quite rough for now, especially `main.c`, which is set up to produce the demo images and animations.

Nothing is vibe coded with a few small exceptions that land outside the intended scope of the project:
- The `DEFINE` macro in `asm_offsets.c` used to emit `.ascii` directives into the compiled assembly
- The `sed` command in `build.sh` that scrapes those `.ascii` directives to build a header file of C struct member offsets
- `load_png` and `save_png` in `png_utils.c` and `png_utils.h`

I also included a simple depth-of-field filter which is not physically based and just uses Gaussian blurring driven by the difference between the focus distance and the depth map.

## Sample outputs

![Low angle](output/full_low_angle/00000/filtered_image.png)

![High angle](output/full_high_angle/00000/filtered_image.png)

https://github.com/user-attachments/assets/0a4f24b4-d3e4-4d06-9828-18f1d4a1baa4

## Ideas for the future

There are still many ways this project could be improved and expanded. These include (non-exhaustive):
- Supersampling to address antialiasing
- Dithering to address color banding
- Fixing the "twinkling" artifact seen in the specular highlights in the animation
- Mesh rendering using [BSP](https://en.wikipedia.org/wiki/Binary_space_partitioning)-based ray-mesh intersections or similar
- Experimenting with more advanced SIMD instructions
- Writing larger parts in assembly (maybe the ray intersection and rendering code)
- Test suite to systematically compare the assembly versus C code
- More principled diffuse lighting (right now it's only Lambertian)
- More principled depth-of-field blur
- Replacing shell scripts with a Makefile
- Blog post

## Usage:

Build:
```bash
$ ./get-libspng.sh  # clone libspng, which is used to read/write PNG files
$ ./build.sh        # compile the project
$ mkdir output      # make a directory to save the rendered images
```
Run:
```bash
./simple-ray-tracer
```
