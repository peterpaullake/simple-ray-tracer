#include "ray.h"

void get_camera_ray(const vector2f_s *x_screen,
                    const camera_s *camera,
                    ray_s *ray_world) {
    // Transform the screen space coordinates to a vector
    // in camera space pointing in the appropriate direction
    vector3f_s ray_direction_camera;
    ray_direction_camera.x = x_screen->x * tanf(0.5f * camera->horizontal_fov);
    ray_direction_camera.z = x_screen->y * camera->aspect_ratio * tanf(0.5f * camera->horizontal_fov);
    ray_direction_camera.y = 1.0f;

    // The above ray direction in camera space can also
    // be interpreted as a position in camera space.
    // We transform this position to world space, then
    // subtract the camera's position in world space
    // to calculate the ray's direction in world space.
    vector3f_s ray_endpoint_world;
    transform_camera_to_world(&ray_direction_camera, camera, &ray_endpoint_world);
    vector3f_s ray_direction_world;
    subtract_vector3f(&ray_endpoint_world, &camera->pos_world, &ray_direction_world);
    normalize_vector3f(&ray_direction_world);

    ray_world->pos = camera->pos_world;
    ray_world->dir = ray_direction_world;
}

static bool get_ray_sphere_intersection(const ray_s *ray,
                                        const sphere_s *sphere,
                                        ray_intersection_s *intersection) {
    vector3f_s diff;
    subtract_vector3f(&ray->pos, &sphere->pos, &diff);

    // Set up the quadratic equation that represents the
    // intersection of the given ray with the given sphere:
    // a = norm(ray->dir)^2
    // b = 2 dot(ray->dir, ray->pos - sphere->pos)
    // c = square(norm(ray->pos - sphere->pos)) - sphere->radius^2
    float a = dot_vector3f(&ray->dir, &ray->dir);
    float b = 2.0f * dot_vector3f(&ray->dir, &diff);
    float c = dot_vector3f(&diff, &diff) - sphere->radius * sphere->radius;

    float discriminant = b * b - 4.0f * a * c;
    if (discriminant <= 0.0f) {
        // The ray osculates (just touches) or doesn't intersect the sphere
        return false;
    } else {
        float root1 = (-b - sqrtf(discriminant)) / (2.0f * a);
        float root2 = (-b + sqrtf(discriminant)) / (2.0f * a);

        if (root1 < 0.0f && root2 < 0.0f) {
            // The ray doesn't intersect the sphere when tracing forward
            return false;
        }

        float smallest_non_negative_root;
        if (root1 >= 0.0f && root2 >= 0.0f) {
            smallest_non_negative_root = fminf(root1, root2);
        } else if (root1 >= 0.0f) {
            smallest_non_negative_root = root1;
        } else {
            smallest_non_negative_root = root2;
        }

        // Set the intersection to the first point on the sphere that the ray intersects
        intersection->pos.x = ray->pos.x + smallest_non_negative_root * ray->dir.x;
        intersection->pos.y = ray->pos.y + smallest_non_negative_root * ray->dir.y;
        intersection->pos.z = ray->pos.z + smallest_non_negative_root * ray->dir.z;

        subtract_vector3f(&intersection->pos, &sphere->pos, &intersection->normal);
        normalize_vector3f(&intersection->normal);
        if (sphere->flipped_normals) scale_vector3f(-1.0f, &intersection->normal);

        intersection->material = *sphere->material;
        return true;
    }
}

static float calculate_signed_triangle_area(const vector3f_s *p1,
                                            const vector3f_s *p2,
                                            const vector3f_s *p3,
                                            const vector3f_s *triangle_normal) {
    // For convenience, shift `p1`, `p2`, and `p3` so that `p1` is zero
    vector3f_s q2;
    vector3f_s q3;
    subtract_vector3f(p2, p1, &q2);
    subtract_vector3f(p3, p1, &q3);

    // Create a 2D basis for the 3D triangle points:
    // `bx` points from `p1` to `p2`, while `by` is
    // orthogonal to `bx` and the triangle's normal
    vector3f_s bx = q2;
    normalize_vector3f(&bx);
    vector3f_s by;
    cross_vector3f(&bx, triangle_normal, &by);
    normalize_vector3f(&by);

    // Convert the 3D triangle points to 2D
    vector2f_s r2 = {dot_vector3f(&bx, &q2), dot_vector3f(&by, &q2)};
    vector2f_s r3 = {dot_vector3f(&bx, &q3), dot_vector3f(&by, &q3)};

    // Return half the determinant of the 2 x 2 matrix that
    // has `r2` and `r3` as column vectors, which is equal to
    // the signed area of the triangle defined by `r2` and `r3`
    // https://en.wikipedia.org/wiki/Determinant#Parallelogram_area
    // Because the 2D basis is set up to be aligned with the triangle's
    // (p1, p2) edge, this reduces to Heron's formula up to a sign flip.
    return 0.5f * (r2.x * r3.y - r3.x * r2.y);
}

static void calculate_triangle_areal_coordinates(const vector3f_s *p,
                                                 const vector3f_s *p1,
                                                 const vector3f_s *p2,
                                                 const vector3f_s *p3,
                                                 const vector3f_s *triangle_normal,
                                                 vector3f_s *p_areal) {
    // https://en.wikipedia.org/wiki/Barycentric_coordinate_system
    float signed_area = calculate_signed_triangle_area(p1, p2, p3, triangle_normal);
    float signed_area1 = calculate_signed_triangle_area(p, p2, p3, triangle_normal);
    float signed_area2 = calculate_signed_triangle_area(p1, p, p3, triangle_normal);
    float signed_area3 = calculate_signed_triangle_area(p1, p2, p, triangle_normal);
    p_areal->x = signed_area1 / signed_area;
    p_areal->y = signed_area2 / signed_area;
    p_areal->z = signed_area3 / signed_area;
}

static bool is_interior_point_of_triangle(const vector3f_s *p,
                                          const vector3f_s *p1,
                                          const vector3f_s *p2,
                                          const vector3f_s *p3,
                                          const vector3f_s *triangle_normal,
                                          vector3f_s *p_areal) {
    calculate_triangle_areal_coordinates(p, p1, p2, p3, triangle_normal, p_areal);
    return p_areal->x >= 0.0f && p_areal->y >= 0.0f && p_areal->z >= 0.0f;
}

#if 0
/**
 * Returns whether the given point `p` is inside the given triangle
 * by setting up three planes and querying which side of them `p` is
 * on. Unused for now. If the above `is_interior_point_of_triangle`
 * turns out to be too slow, we might consider using this instead.
 */
static bool is_interior_point_of_triangle_fast(const vector3f_s *p,
                                               const vector3f_s *p1,
                                               const vector3f_s *p2,
                                               const vector3f_s *p3,
                                               const vector3f_s *triangle_normal) {
    const vector3f_s *vertices[] = {p1, p2, p3};

    // For each side of the triangle, build a plane that intersects
    // it and whose normal is orthogonal to the triangle's normal
    float plane_dot_products[3];
    for (unsigned i = 0; i < 3; i++) {
        vector3f_s vertex_diff;
        subtract_vector3f(vertices[(i + 1) % 3], vertices[i], &vertex_diff);

        const vector3f_s *plane_p = vertices[i];
        vector3f_s plane_normal;
        cross_vector3f(&vertex_diff, triangle_normal, &plane_normal);

        vector3f_s plane_diff;
        subtract_vector3f(p, plane_p, &plane_diff);
        plane_dot_products[i] = dot_vector3f(&plane_diff, &plane_normal);
    }

    // Return whether the point is on the same side
    // of the three planes we constructed above
    bool all_side1 =
        (plane_dot_products[0] >= 0.0f &&
         plane_dot_products[1] >= 0.0f &&
         plane_dot_products[2] >= 0.0f);
    bool all_side2 =
        (plane_dot_products[0] <= 0.0f &&
         plane_dot_products[1] <= 0.0f &&
         plane_dot_products[2] <= 0.0f);
    return all_side1 || all_side2;
}
#endif

static bool get_ray_plane_intersection(const ray_s *ray,
                                       const vector3f_s *plane_p,
                                       const vector3f_s *plane_normal,
                                       vector3f_s *intersection_pos) {
    // Check whether the ray intersects the plane
    float denominator = dot_vector3f(&ray->dir, plane_normal);
    if (fabs(denominator) < EPSILON) {
        // The ray either doesn't intersect the plane or lies completely in the plane
        return false;
    }
    vector3f_s plane_p_minus_ray_pos;
    subtract_vector3f(plane_p, &ray->pos, &plane_p_minus_ray_pos);
    float t = dot_vector3f(&plane_p_minus_ray_pos, plane_normal) / denominator;
    if (t <= 0.0f) {
        // The ray osculates (just touches) or doesn't intersect the plane
        return false;
    }

    *intersection_pos = (vector3f_s) {
        ray->pos.x + t * ray->dir.x,
        ray->pos.y + t * ray->dir.y,
        ray->pos.z + t * ray->dir.z
    };
    return true;
}

static bool get_ray_quad_intersection(const ray_s *ray,
                                      const void *quad,
                                      bool is_image_quad,
                                      ray_intersection_s *intersection) {
    const vector3f_s *quad_p1;
    const vector3f_s *quad_p2;
    const vector3f_s *quad_p3;
    const vector3f_s *quad_p4;
    const vector3f_s *quad_normal;
    if (is_image_quad) {
        quad_p1 = &((const image_quad_s *) quad)->p1;
        quad_p2 = &((const image_quad_s *) quad)->p2;
        quad_p3 = &((const image_quad_s *) quad)->p3;
        quad_p4 = &((const image_quad_s *) quad)->p4;
        quad_normal = &((const image_quad_s *) quad)->normal;
    } else {
        quad_p1 = &((const quad_s *) quad)->p1;
        quad_p2 = &((const quad_s *) quad)->p2;
        quad_p3 = &((const quad_s *) quad)->p3;
        quad_p4 = &((const quad_s *) quad)->p4;
        quad_normal = &((const quad_s *) quad)->normal;
    }

    // Get the plane on which the quad lies (assuming all points
    // on the quad are co-planar) in (point, normal) form
    const vector3f_s *plane_p = quad_p1;
    const vector3f_s *plane_normal = quad_normal;

    // Return if the ray doesn't intersect the plane
    vector3f_s plane_intersection_pos;
    if (!get_ray_plane_intersection(ray, plane_p, plane_normal, &plane_intersection_pos)) {
        return false;
    }

    // Check whether the ray intersects either triangle of the quad
    vector3f_s p_areal1;
    bool intersects1 =
        is_interior_point_of_triangle(&plane_intersection_pos,
                                      quad_p1,
                                      quad_p2,
                                      quad_p3,
                                      plane_normal,
                                      &p_areal1);
    vector3f_s p_areal2;
    bool intersects2 = false;
    if (!intersects1) {
        intersects2 =
            is_interior_point_of_triangle(&plane_intersection_pos,
                                          quad_p3,
                                          quad_p4,
                                          quad_p1,
                                          plane_normal,
                                          &p_areal2);
    }

    if (intersects1 || intersects2) {
        intersection->pos = plane_intersection_pos;
        intersection->normal = *plane_normal;
        if (is_image_quad) {
            // Interpolate the (u, v)-coordinates
            const vector3f_s *p_areal = intersects1 ? &p_areal1 : &p_areal2;
            vector2f_s uv;
            if (intersects1) {
                uv = (vector2f_s) {p_areal->x + p_areal->y, p_areal->y + p_areal->z};
            } else {
                uv = (vector2f_s) {1.0f - (p_areal->x + p_areal->y), 1.0f - (p_areal->y + p_areal->z)};
            }
            const texture_s *diffuse_texture = &((const image_quad_s *) quad)->diffuse_texture;
            color3f_s diffuse_color = {
                sample_texture_bilinear(diffuse_texture, uv.x, uv.y, 0),
                sample_texture_bilinear(diffuse_texture, uv.x, uv.y, 1),
                sample_texture_bilinear(diffuse_texture, uv.x, uv.y, 2),
            };
            const texture_s *auxiliary_texture = &((const image_quad_s *) quad)->auxiliary_texture;
            float auxiliary_value = sample_texture_bilinear(auxiliary_texture, uv.x, uv.y, 0);
            intersection->material = (material_s) {
                /* diffuse_factor = */ 1.0f,
                /* diffuse_color = */ diffuse_color,
                // The specular factor is set to be always > 0 to avoid
                // artifacts introduced by the depth of field blurring
                /* specular_factor = */ auxiliary_value + EPSILON,
                /* transmission_factor = */ auxiliary_value,
                /* roughness = */ 0.0f,
                /* ior = */ 1.0f
            };
        } else {
            intersection->material = *((const quad_s *) quad)->material;
        }
        return true;
    } else {
        return false;
    }
}

#if 0
static bool get_ray_quad_intersection(const ray_s *ray,
                                      const void *quad,
                                      bool is_image_quad,
                                      ray_intersection_s *intersection) {
    const vector3f_s *quad_p1;
    const vector3f_s *quad_p2;
    const vector3f_s *quad_p3;
    const vector3f_s *quad_p4;
    const vector3f_s *quad_normal;
    if (is_image_quad) {
        quad_p1 = &((const image_quad_s *) quad)->p1;
        quad_p2 = &((const image_quad_s *) quad)->p2;
        quad_p3 = &((const image_quad_s *) quad)->p3;
        quad_p4 = &((const image_quad_s *) quad)->p4;
        quad_normal = &((const image_quad_s *) quad)->normal;
    } else {
        quad_p1 = &((const quad_s *) quad)->p1;
        quad_p2 = &((const quad_s *) quad)->p2;
        quad_p3 = &((const quad_s *) quad)->p3;
        quad_p4 = &((const quad_s *) quad)->p4;
        quad_normal = &((const quad_s *) quad)->normal;
    }

    // Get the plane on which the quad lies (assuming all points
    // on the quad are co-planar) in (point, normal) form
    const vector3f_s *plane_p = quad_p1;
    const vector3f_s *plane_normal = quad_normal;

    // Check whether the ray intersects the plane
    float denominator = dot_vector3f(&ray->dir, plane_normal);
    if (fabs(denominator) < EPSILON) {
        // The ray either doesn't intersect the plane or lies completely in the plane
        return false;
    }
    vector3f_s plane_p_minus_ray_pos;
    subtract_vector3f(plane_p, &ray->pos, &plane_p_minus_ray_pos);
    float t = dot_vector3f(&plane_p_minus_ray_pos, plane_normal) / denominator;
    if (t <= 0.0f) {
        // The ray osculates (just touches) or doesn't intersect the plane
        return false;
    }

    vector3f_s plane_intersection_pos = {
        ray->pos.x + t * ray->dir.x,
        ray->pos.y + t * ray->dir.y,
        ray->pos.z + t * ray->dir.z
    };

    // Check whether the ray intersects either triangle of the quad
    vector3f_s p_areal1;
    bool intersects1 =
        is_interior_point_of_triangle(&plane_intersection_pos,
                                      quad_p1,
                                      quad_p2,
                                      quad_p3,
                                      plane_normal,
                                      &p_areal1);
    vector3f_s p_areal2;
    bool intersects2 = false;
    if (!intersects1) {
        intersects2 =
            is_interior_point_of_triangle(&plane_intersection_pos,
                                          quad_p3,
                                          quad_p4,
                                          quad_p1,
                                          plane_normal,
                                          &p_areal2);
    }

    if (intersects1 || intersects2) {
        intersection->pos = plane_intersection_pos;
        intersection->normal = *plane_normal;
        if (is_image_quad) {
            // Interpolate the (u, v)-coordinates
            const vector3f_s *p_areal = intersects1 ? &p_areal1 : &p_areal2;
            vector2f_s uv;
            if (intersects1) {
                uv = (vector2f_s) {p_areal->z, p_areal->y + p_areal->z};
            } else {
                uv = (vector2f_s) {p_areal->x + p_areal->y, p_areal->x};
            }
            const texture_s *texture = &((const image_quad_s *) quad)->texture;
            color3f_s diffuse_color = {
                sample_texture_bilinear(texture, uv.x, uv.y, 0),
                sample_texture_bilinear(texture, uv.x, uv.y, 1),
                sample_texture_bilinear(texture, uv.x, uv.y, 2),
            };
            intersection->material = (material_s) {
                /* diffuse_factor */ 1.0f,
                /* diffuse_color */ diffuse_color,
                /* specular_factor */ 0.0f,
                /* transmission_factor */ 0.0f,
                /* ior */ 1.0f
            };
        } else {
            intersection->material = *((const quad_s *) quad)->material;
        }
        return true;
    } else {
        return false;
    }
}
#endif

#define _UPDATE_MIN(value, new_value, override)  \
    do {                                        \
        if (override || new_value < value) {    \
            value = new_value;                  \
        }                                       \
    } while (0)

#define _UPDATE_ARGMAX(arg, value, new_arg, new_value, override) \
    do {                                                        \
        if (override || new_value > value) {                    \
            value = new_value;                                  \
            arg = new_arg;                                      \
        }                                                       \
    } while (0)

/**
 * Returns whether the given ray intersects the given box,
 * optionally returning the intersection position and normal.
 * `shift` is an optional parameter that translates the box
 * before calculating the intersection.
 */
static bool get_ray_box_intersection(const ray_s *ray,
                                     const box_s *box,
                                     const vector3f_s *shift,
                                     vector3f_s *intersection_pos,
                                     vector3f_s *intersection_normal) {
    vector3f_s box_pos = box->pos;
    if (shift) add_vector3f(&box_pos, shift, &box_pos);

    // Calculate box bounds
    float x_min = box_pos.x - box->dims.x / 2.0f;
    float x_max = box_pos.x + box->dims.x / 2.0f;
    float y_min = box_pos.y - box->dims.y / 2.0f;
    float y_max = box_pos.y + box->dims.y / 2.0f;
    float z_min = box_pos.z - box->dims.z / 2.0f;
    float z_max = box_pos.z + box->dims.z / 2.0f;

    float inv_dir_x = 1.0f / ray->dir.x;
    float inv_dir_y = 1.0f / ray->dir.y;
    float inv_dir_z = 1.0f / ray->dir.z;

    // Calculate intersections with each slab
    float t_x1 = (x_min - ray->pos.x) * inv_dir_x;
    float t_x2 = (x_max - ray->pos.x) * inv_dir_x;
    bool use_x = fabs(ray->dir.x) > EPSILON;

    float t_y1 = (y_min - ray->pos.y) * inv_dir_y;
    float t_y2 = (y_max - ray->pos.y) * inv_dir_y;
    bool use_y = fabs(ray->dir.y) > EPSILON;

    float t_z1 = (z_min - ray->pos.z) * inv_dir_z;
    float t_z2 = (z_max - ray->pos.z) * inv_dir_z;
    bool use_z = fabs(ray->dir.z) > EPSILON;

    // The intuition is that a necessary and sufficient condition
    // for a point to be inside the box is for the point to be
    // inside all three slabs. Consider the two cases:
    // 1. The ray intersects the box. In this case, tracing along the ray,
    // the point where the ray enters a slab for the last time is the
    // entry point to the box, and the point where the ray exits a slab
    // for the first time is the exit point of the box.
    // 2. The ray doesn't intersect the box. In this case, no point
    // on the ray is inside all three slabs. So, tracing along the ray,
    // the point where the ray enters a slab for the last time will
    // occur after the point where it exits a slab for the first time.

    // Find the furthest entry point into the three slabs
    unsigned entry_axis;
    float t_entry = NAN;
    if (use_x) _UPDATE_ARGMAX(entry_axis, t_entry, 0, fminf(t_x1, t_x2), isnan(t_entry));
    if (use_y) _UPDATE_ARGMAX(entry_axis, t_entry, 1, fminf(t_y1, t_y2), isnan(t_entry));
    if (use_z) _UPDATE_ARGMAX(entry_axis, t_entry, 2, fminf(t_z1, t_z2), isnan(t_entry));
    assert(!isnan(t_entry));

    // Find the closest exit point out of the three slabs
    float t_exit = NAN;
    if (use_x) _UPDATE_MIN(t_exit, fmaxf(t_x1, t_x2), isnan(t_exit));
    if (use_y) _UPDATE_MIN(t_exit, fmaxf(t_y1, t_y2), isnan(t_exit));
    if (use_z) _UPDATE_MIN(t_exit, fmaxf(t_z1, t_z2), isnan(t_exit));
    assert(!isnan(t_exit));

    // t_exit <= 0 means the box is behind or at the ray origin.
    // t_entry > t_exit means the ray misses the box entirely.
    if (t_exit <= 0.0f || t_entry > t_exit) return false;

    // Calculate the intersection point and normal
    vector3f_s entry_pos = (vector3f_s) {
        ray->pos.x + t_entry * ray->dir.x,
        ray->pos.y + t_entry * ray->dir.y,
        ray->pos.z + t_entry * ray->dir.z
    };
    if (intersection_pos) *intersection_pos = entry_pos;
    if (intersection_normal) {
        vector3f_s rel_entry_pos;
        subtract_vector3f(&entry_pos, &box_pos, &rel_entry_pos);
        *intersection_normal = (vector3f_s) {0.0f, 0.0f, 0.0f};
        switch (entry_axis) {
        case 0:
            intersection_normal->x = rel_entry_pos.x <= 0.0f ? -1.0f : 1.0f;
            break;
        case 1:
            intersection_normal->y = rel_entry_pos.y <= 0.0f ? -1.0f : 1.0f;
            break;
        case 2:
            intersection_normal->z = rel_entry_pos.z <= 0.0f ? -1.0f : 1.0f;
            break;
        default:
            assert(false);
        }
    }

    return true;
}

static float my_fmodf(float x, float y) {
    // `fmodf` works as expected when its first argument
    // is non-negative, but unexpectedly returns a negative
    // remainder otherwise. So we take care to always pass
    // in a non-negative first argument.
    if (x >= 0.0f) {
        return fmodf(x, y);
    } else {
        return y - fmodf(-x, y);
    }
}

static float tile_number(float x, float tile_width) {
    return my_fmodf(x + tile_width / 2.0f, tile_width) - tile_width / 2.0f;
}

static bool get_ray_checkerboard_intersection(const ray_s *ray,
                                              const checkerboard_s *checkerboard,
                                              ray_intersection_s *intersection) {
    #if 0
    // Debug block that draws just a single tile
    ray_intersection_s in;
    vector3f_s box_shift = {-1.0f, 1.5f, 0.0f};
    bool intersects =
        get_ray_box_intersection(ray,
                                 &checkerboard->tile_box,
                                 /* shift = */ &box_shift,
                                 &in.pos,
                                 &in.normal);
    if (intersects) {
        in.material = *checkerboard->black_material;
        *intersection = in;
    }
    return intersects;
    #endif

    #if 1
    // Return if the ray doesn't intersect the floor plane
    const vector3f_s plane_p = {0.0f, 0.0f, 0.0f};
    const vector3f_s plane_normal = {0.0f, 0.0f, 1.0f};
    vector3f_s intersection_pos;
    if (!get_ray_plane_intersection(ray, &plane_p, &plane_normal, &intersection_pos)) {
        return false;
    }

    float tile_width = checkerboard->tile_width;

    // Move the box to reflect the tiling
    vector3f_s tiled_intersection_pos = {
        tile_number(intersection_pos.x, tile_width),
        tile_number(intersection_pos.y, tile_width),
        intersection_pos.z
    };

    // Calculate the shift for the center box
    vector3f_s center_box_shift;
    subtract_vector3f(&intersection_pos, &tiled_intersection_pos, &center_box_shift);

    bool intersects_checkerboard = false;
    float closest_intersection_dist2;
    ray_intersection_s closest_intersection;

    // Check the tiles in the immediate neighborhood
    for (int drow = -1; drow <= 1; drow++) {
        for (int dcol = -1; dcol <= 1; dcol++) {
            vector3f_s box_shift = center_box_shift;
            box_shift.x += dcol * tile_width;
            box_shift.y += drow * tile_width;

            ray_intersection_s in;
            bool intersects =
                get_ray_box_intersection(ray,
                                         &checkerboard->tile_box,
                                         &box_shift,
                                         &in.pos,
                                         &in.normal);
            if (intersects) {
                vector3f_s diff;
                subtract_vector3f(&in.pos, &ray->pos, &diff);
                float dist2 = dot_vector3f(&diff, &diff);

                if (!intersects_checkerboard || dist2 < closest_intersection_dist2) {
                    // Set the material
                    bool is_even_row =
                        my_fmodf(in.pos.y + tile_width / 2.0f, 2.0f * tile_width) < tile_width;
                    bool is_even_col =
                        my_fmodf(in.pos.x + tile_width / 2.0f, 2.0f * tile_width) < tile_width;
                    bool is_even = is_even_row ? is_even_col : !is_even_col;
                    if (is_even) {
                        in.material = *checkerboard->white_material;
                    } else {
                        in.material = *checkerboard->black_material;
                    }

                    // The ray-checkerboard intersection implemented by this
                    // function is only approximate and doesn't work at grazing
                    // angles. A ray's reflection with a tile's side face can
                    // produce a new ray that grazes the checkerboard, so in this
                    // case, we simply don't allow for specular reflection. Since
                    // the side faces are relatively small compared to the top and
                    // bottom faces, this doesn't seem to have a large visual impact.
                    if (fabs(in.normal.z) < 1.0f - EPSILON) {
                        in.material.specular_factor = 0.0f;
                    }

                    intersects_checkerboard = true;
                    closest_intersection_dist2 = dist2;
                    closest_intersection = in;
                }
            }
        }
    }

    if (intersects_checkerboard) *intersection = closest_intersection;
    return intersects_checkerboard;
    #endif
}

bool get_ray_scene_intersection(const ray_s *ray,
                                const scene_s *scene,
                                bool simulate_roughness,
                                ran1_state_s *roughness_rng_state,
                                ray_intersection_s *intersection) {
    bool intersects_scene = false;
    float closest_intersection_dist2;
    ray_intersection_s closest_intersection;

    // Check spheres, quads, image quads, and the checkerboard
    for (unsigned object_type = 0; object_type < 4; object_type++) {
        size_t n_objects;
        switch (object_type) {
        case 0:
            n_objects = scene->n_spheres;
            break;
        case 1:
            n_objects = scene->n_quads;
            break;
        case 2:
            n_objects = scene->n_image_quads;
            break;
        case 3:
            // Checkerboard
            n_objects = 1;
            break;
        default:
            assert(false);
        }

        // Check the objects
        for (size_t i = 0; i < n_objects; i++) {
            bool intersects;
            ray_intersection_s in;

            switch (object_type) {
            case 0:
                intersects = get_ray_sphere_intersection(ray, &scene->spheres[i], &in);
                break;
            case 1:
                intersects =
                    get_ray_quad_intersection(ray,
                                              &scene->quads[i],
                                              /* is_image_quad = */ false,
                                              &in);
                break;
            case 2:
                intersects =
                    get_ray_quad_intersection(ray,
                                              &scene->image_quads[i],
                                              /* is_image_quad = */ true,
                                              &in);
                break;
            case 3:
                if (scene->checkerboard)
                    intersects = get_ray_checkerboard_intersection(ray, scene->checkerboard, &in);
                break;
            default:
                assert(false);
            }

            if (intersects) {
                if (intersection) {
                    vector3f_s diff;
                    subtract_vector3f(&in.pos, &ray->pos, &diff);
                    float dist2 = dot_vector3f(&diff, &diff);

                    if (!intersects_scene || dist2 < closest_intersection_dist2) {
                        intersects_scene = true;
                        closest_intersection_dist2 = dist2;
                        closest_intersection = in;
                    }
                } else {
                    return true;
                }
            }
        }
    }

    if (intersects_scene && intersection) {
        *intersection = closest_intersection;
        if (simulate_roughness) {
            perturb_unit_vector(&intersection->normal,
                                intersection->material.roughness,
                                roughness_rng_state);
        }
    }
    return intersects_scene;
}

void nudge_ray(ray_s *ray, float amount) {
    ray->pos.x += amount * ray->dir.x;
    ray->pos.y += amount * ray->dir.y;
    ray->pos.z += amount * ray->dir.z;
}
