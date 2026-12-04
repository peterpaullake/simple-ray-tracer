#ifndef RENDER_H
#define RENDER_H

#include <math.h>    // for INFINITY
#include <stdbool.h>
#include <stddef.h>  // for size_t

#include "color.h"
#include "epsilon.h"
#include "multithreading.h"
#include "ray.h"
#include "scene.h"
#include "vector.h"

typedef enum {
    RENDER_LEVEL_UNSHADED,
    RENDER_LEVEL_LAMBERTIAN_NO_SHADOWS,
    RENDER_LEVEL_LAMBERTIAN_WITH_SIMPLE_SHADOWS,
    RENDER_LEVEL_LAMBERTIAN_WITH_TINTED_SHADOWS,
    RENDER_LEVEL_FULL
} render_level_e;

/**
 * Renders the scene to an image.
 */
void render_scene(const scene_s *scene,
                  render_level_e render_level,
                  float *diffuse_component,
                  float *specular_component,
                  float *transmissive_component,
                  float *diffuse_depth_map,
                  float *specular_depth_map,
                  unsigned image_width,
                  unsigned image_height,
                  size_t n_threads);

/**
 * Returns the distance from the camera along the
 * optical axis to a given point in world space.
 */
float calculate_camera_depth_of_point(const vector3f_s *p, const camera_s *scene);

#endif
