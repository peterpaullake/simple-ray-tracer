#ifndef SCENE_UTILS_H
#define SCENE_UTILS_H

#include "random.h"
#include "scene.h"
#include "vector.h"

void init_checkerboard(checkerboard_s *checkerboard,
                       float tile_width,
                       float tile_height,
                       float spacing_factor,
                       const material_s *black_material,
                       const material_s *white_material);

/**
 * Randomly sets the positions of the given lights uniformly on the given sphere.
 */
void populate_lights_on_sphere(const sphere_s *sphere,
                               float brightness,
                               light_s *lights,
                               size_t n_lights,
                               ran1_state_s *rng_state);

#endif
