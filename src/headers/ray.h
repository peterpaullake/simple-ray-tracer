#ifndef RAY_H
#define RAY_H

#include <assert.h>
#include <math.h>  // for isnan
#include <stdbool.h>

#include "epsilon.h"
#include "scene.h"
#include "vector.h"

typedef struct {
    vector3f_s pos;
    vector3f_s dir;
} ray_s;

typedef struct {
    vector3f_s pos;
    vector3f_s normal;
    material_s material;
} ray_intersection_s;

void get_camera_ray(const vector2f_s *x_screen,
                    const camera_s *camera,
                    ray_s *ray_world);

/**
 * Returns whether the given ray intersects the given scene,
 * returning the details of the intersection in the `intersection`
 * object if given, or otherwise skipping the detailed calculations.
 */
bool get_ray_scene_intersection(const ray_s *ray,
                                const scene_s *scene,
                                bool simulate_roughness,
                                ran1_state_s *roughness_rng_state,
                                ray_intersection_s *intersection);

/**
 * Shifts the given ray along its direction by the given amount.
 */
void nudge_ray(ray_s *ray, float amount);

#endif
