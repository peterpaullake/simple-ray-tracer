#include <math.h>    // for logf
#include <stddef.h>  // for size_t

#include "color.h"
#include "multithreading.h"

void apply_dof_blur(const float *input_image,
                    const float *depth_map,
                    float *output_image,
                    float focus_distance,
                    float blur_radius_per_focus_difference,
                    float bleed_factor,
                    unsigned image_width,
                    unsigned image_height,
                    size_t n_threads);
