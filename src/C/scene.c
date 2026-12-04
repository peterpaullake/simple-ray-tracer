#include "scene.h"

void transform_world_to_camera(const vector3f_s *p_world,
                               const camera_s *camera,
                               vector3f_s *p_camera) {
    p_camera->x = p_world->x - camera->pos_world.x;
    p_camera->y = p_world->y - camera->pos_world.y;
    p_camera->z = p_world->z - camera->pos_world.z;

    // Rotate the camera. The order is of course not arbitrary,
    // but (z, x, y) seems a natural enough parameterization
    rotate_z(p_camera, -camera->rot_world.z);
    rotate_x(p_camera, -camera->rot_world.x);
    rotate_y(p_camera, -camera->rot_world.y);
}

void transform_camera_to_world(const vector3f_s *p_camera,
                               const camera_s *camera,
                               vector3f_s *p_world) {
    *p_world = *p_camera;
    rotate_y(p_world, camera->rot_world.y);
    rotate_x(p_world, camera->rot_world.x);
    rotate_z(p_world, camera->rot_world.z);

    p_world->x += camera->pos_world.x;
    p_world->y += camera->pos_world.y;
    p_world->z += camera->pos_world.z;
}

void transform_camera_to_screen(const vector3f_s *p_camera,
                                const camera_s *camera,
                                vector2f_s *p_screen) {
    float prefactor_x = 1.0f / tanf(0.5f * camera->horizontal_fov);
    float prefactor_y = prefactor_x / camera->aspect_ratio;
    p_screen->x = prefactor_x * p_camera->x / p_camera->y;
    p_screen->y = prefactor_y * p_camera->z / p_camera->y;
}

void transform_world_to_screen(const vector3f_s *p_world,
                               const camera_s *camera,
                               vector2f_s *p_screen) {
    vector3f_s x_camera;

    transform_world_to_camera(p_world, camera, &x_camera);
    transform_camera_to_screen(&x_camera, camera, p_screen);
}
