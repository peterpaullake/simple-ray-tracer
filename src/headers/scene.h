#ifndef SCENE_H
#define SCENE_H

#include <math.h>    // for tanf
#include <stdbool.h>
#include <stddef.h>  // for size_t

#include "color.h"
#include "texture.h"
#include "vector.h"

typedef struct {
    float horizontal_fov;
    float aspect_ratio;
    vector3f_s pos_world;
    vector3f_s rot_world;
} camera_s;

typedef struct {
    float diffuse_factor;
    color3f_s diffuse_color;
    float specular_factor;
    float transmission_factor;
    float roughness;
    float ior;
} material_s;

typedef struct {
    vector3f_s pos;
    float radius;
    bool flipped_normals;
    const material_s *material;
} sphere_s;

typedef struct {
    vector3f_s p1;
    vector3f_s p2;
    vector3f_s p3;
    vector3f_s p4;
    vector3f_s normal;
    const material_s *material;
} quad_s;

typedef struct {
    vector3f_s p1;
    vector3f_s p2;
    vector3f_s p3;
    vector3f_s p4;
    vector3f_s normal;
    texture_s diffuse_texture;
    texture_s auxiliary_texture;
} image_quad_s;

typedef struct {
    vector3f_s pos;
    vector3f_s dims;
} box_s;

typedef struct {
    float tile_width;
    float tile_height;
    float spacing_factor;
    const material_s *black_material;
    const material_s *white_material;
    box_s tile_box;
} checkerboard_s;

typedef struct {
    vector3f_s p1;
    vector3f_s p2;
    vector3f_s p3;
    vector3f_s normal;
    const material_s *material;
} triangle_s;

typedef struct {
    vector3f_s pos;
    float brightness;
} light_s;

typedef struct {
    camera_s camera;
    sphere_s *spheres;
    size_t n_spheres;
    quad_s *quads;
    size_t n_quads;
    image_quad_s *image_quads;
    size_t n_image_quads;
    checkerboard_s *checkerboard;
    light_s *lights;
    size_t n_lights;
} scene_s;

/**
 * Transforms the given point from world space to camera space.
 */
void transform_world_to_camera(const vector3f_s *p_world,
                               const camera_s *camera,
                               vector3f_s *p_camera);

/**
 * Transforms the given point from camera space to world space.
 */
void transform_camera_to_world(const vector3f_s *p_camera,
                               const camera_s *camera,
                               vector3f_s *p_world);

/**
 * Transforms the given point from camera space to screen space.
 */
void transform_camera_to_screen(const vector3f_s *p_camera,
                                const camera_s *camera,
                                vector2f_s *p_screen);

/**
 * Transforms the given point from world space to screen space.
 */
void transform_world_to_screen(const vector3f_s *p_world,
                               const camera_s *camera,
                               vector2f_s *p_screen);

#endif
