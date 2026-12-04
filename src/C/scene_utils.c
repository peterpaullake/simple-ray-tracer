#include "scene_utils.h"

void init_checkerboard(checkerboard_s *checkerboard,
                       float tile_width,
                       float tile_height,
                       float spacing_factor,
                       const material_s *black_material,
                       const material_s *white_material) {
    checkerboard->tile_width = tile_width;
    checkerboard->tile_height = tile_height;
    checkerboard->spacing_factor = spacing_factor;
    checkerboard->black_material = black_material;
    checkerboard->white_material = white_material;
    checkerboard->tile_box = (box_s) {
        /* pos = */ (vector3f_s) {0.0f, 0.0f, 0.0f},
        /* dims = */ (vector3f_s) {
            spacing_factor * tile_width,
            spacing_factor * tile_width,
            tile_height}
    };
}

void populate_lights_on_sphere(const sphere_s *sphere,
                               float brightness,
                               light_s *lights,
                               size_t n_lights,
                               ran1_state_s *rng_state) {
    for (size_t i = 0; i < n_lights; i++) {
        lights[i].pos.x = 2.0f * ran1(rng_state) - 1.0f;
        lights[i].pos.y = 2.0f * ran1(rng_state) - 1.0f;
        lights[i].pos.z = 2.0f * ran1(rng_state) - 1.0f;
        normalize_vector3f(&lights[i].pos);
        scale_vector3f(sphere->radius, &lights[i].pos);
        add_vector3f(&sphere->pos, &lights[i].pos, &lights[i].pos);
        lights[i].brightness = brightness;
    }
}
