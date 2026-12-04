#include "render.h"

#define _NUDGE_AMOUNT 1e-3f

static void calculate_light_attenuation(const vector3f_s *surface_pos,
                                        const vector3f_s *light_pos,
                                        const scene_s *scene,
                                        unsigned max_intersections,
                                        ran1_state_s *roughness_rng_state,
                                        color3f_s *light_attenuation) {
    // Create a ray from the surface to the light
    ray_s ray;
    ray.pos = *surface_pos;
    subtract_vector3f(light_pos, surface_pos, &ray.dir);
    normalize_vector3f(&ray.dir);

    *light_attenuation = (color3f_s) {1.0f, 1.0f, 1.0f};
    unsigned n_intersections;
    for (n_intersections = 0; n_intersections < max_intersections + 1; n_intersections++) {
        // Slightly shift the ray's position along
        // its direction to avoid self-intersection
        nudge_ray(&ray, _NUDGE_AMOUNT);

        // Calculate the intersection of the ray with the scene
        ray_intersection_s intersection;
        bool intersects =
            get_ray_scene_intersection(&ray,
                                       scene,
                                       /* simulate_roughness = */ true,
                                       roughness_rng_state,
                                       &intersection);

        // If the ray still doesn't have a direct path to
        // the light after the maximum number of intersections,
        // we simply completely attenuate the light
        if ((n_intersections == max_intersections) && intersects) {
            *light_attenuation = (color3f_s) {0.0f, 0.0f, 0.0f};
            break;
        }

        if (intersects) {
            const material_s *material = &intersection.material;
            float transmission_factor = material->transmission_factor;

            if (fabs(transmission_factor) < EPSILON) {
                // The surface is opaque
                *light_attenuation = (color3f_s) {0.0f, 0.0f, 0.0f};
                break;
            } else {
                // Attenuate the light due to this intersection
                light_attenuation->r *= transmission_factor * material->diffuse_color.r;
                light_attenuation->g *= transmission_factor * material->diffuse_color.g;
                light_attenuation->b *= transmission_factor * material->diffuse_color.b;

                // Set up the ray to start from this intersection
                ray.pos = intersection.pos;
            }
        } else {
            break;
        }
    }
}

static void calculate_incident_light_intensity(const ray_s *ray,
                                               const scene_s *scene,
                                               render_level_e render_level,
                                               unsigned max_recursion_depth,
                                               ran1_state_s *roughness_rng_state,
                                               color3f_s *diffuse_intensity,
                                               color3f_s *specular_intensity,
                                               color3f_s *transmissive_intensity) {
    const color3f_s background_intensity = {0.01f, 0.01f, 0.01f};

    // Calculate the intersection of the ray with the scene
    ray_intersection_s intersection;
    bool intersects =
        get_ray_scene_intersection(ray,
                                   scene,
                                   /* simulate_roughness = */ true,
                                   roughness_rng_state,
                                   &intersection);

    if (render_level == RENDER_LEVEL_UNSHADED) {
        *diffuse_intensity = intersects ? intersection.material.diffuse_color : background_intensity;
        *specular_intensity = (color3f_s) {0.0f, 0.0f, 0.0f};
        *transmissive_intensity = (color3f_s) {0.0f, 0.0f, 0.0f};
        return;
    }

    if (intersects) {
        // Include the diffuse contribution
        *diffuse_intensity = (color3f_s) {0.0f, 0.0f, 0.0f};
        float diffuse_factor = fabs(intersection.material.diffuse_factor);
        if (diffuse_factor > EPSILON) {
            for (size_t i = 0; i < scene->n_lights; i++) {
                // Set up a ray that points from the intersection point to the light
                ray_s intersection_to_light;
                intersection_to_light.pos = intersection.pos;
                subtract_vector3f(&scene->lights[i].pos,
                                  &intersection.pos,
                                  &intersection_to_light.dir);
                normalize_vector3f(&intersection_to_light.dir);

                // Slightly shift the ray's position along
                // its direction to avoid self-intersection
                nudge_ray(&intersection_to_light, _NUDGE_AMOUNT);

                // Calculate how much this surface faces the light
                float lambertian_factor =
                    dot_vector3f(&intersection_to_light.dir, &intersection.normal);
                if (lambertian_factor < 0.0f) {
                    lambertian_factor = 0.0f;
                }

                color3f_s light_attenuation;
                if (render_level == RENDER_LEVEL_LAMBERTIAN_NO_SHADOWS) {
                    light_attenuation = (color3f_s) {1.0f, 1.0f, 1.0f};
                } else {
                    // Appropriately attenuate the contribution from
                    // this light if it's blocked or partially blocked
                    calculate_light_attenuation(&intersection.pos,
                                                &scene->lights[i].pos,
                                                scene,
                                                /* max_intersections = */ 8,
                                                roughness_rng_state,
                                                &light_attenuation);
                }

                float light_brightness = scene->lights[i].brightness;

                diffuse_intensity->r += diffuse_factor
                    * intersection.material.diffuse_color.r
                    * lambertian_factor
                    * light_attenuation.r
                    * light_brightness;
                diffuse_intensity->g += diffuse_factor
                    * intersection.material.diffuse_color.g
                    * lambertian_factor
                    * light_attenuation.g
                    * light_brightness;
                diffuse_intensity->b += diffuse_factor
                    * intersection.material.diffuse_color.b
                    * lambertian_factor
                    * light_attenuation.b
                    * light_brightness;
            }
        }

        // Include the specular contribution
        *specular_intensity = (color3f_s) {0.0f, 0.0f, 0.0f};
        float specular_factor = intersection.material.specular_factor;
        if (render_level == RENDER_LEVEL_FULL && fabs(specular_factor) > EPSILON) {
            if (max_recursion_depth > 0) {
                ray_s reflected_ray;
                reflected_ray.pos = intersection.pos;
                get_reflected_direction(&ray->dir, &intersection.normal, &reflected_ray.dir);

                // Slightly shift the ray's position along
                // its direction to avoid self-intersection
                nudge_ray(&reflected_ray, _NUDGE_AMOUNT);

                // Recurse
                color3f_s diffuse_intensity_contribution;
                color3f_s specular_intensity_contribution;
                color3f_s transmissive_intensity_contribution;
                calculate_incident_light_intensity(&reflected_ray,
                                                   scene,
                                                   render_level,
                                                   max_recursion_depth - 1,
                                                   roughness_rng_state,
                                                   &diffuse_intensity_contribution,
                                                   &specular_intensity_contribution,
                                                   &transmissive_intensity_contribution);
                color3f_s intensity_contribution;
                add_colors(&diffuse_intensity_contribution,
                           &specular_intensity_contribution,
                           &intensity_contribution);
                add_colors(&intensity_contribution,
                           &transmissive_intensity_contribution,
                           &intensity_contribution);
                specular_intensity->r += specular_factor * intensity_contribution.r;
                specular_intensity->g += specular_factor * intensity_contribution.g;
                specular_intensity->b += specular_factor * intensity_contribution.b;
            }
        }

        // Include the transmission contribution
        *transmissive_intensity = (color3f_s) {0.0f, 0.0f, 0.0f};
        float transmission_factor = intersection.material.transmission_factor;
        if (render_level == RENDER_LEVEL_FULL && fabs(transmission_factor) > EPSILON) {
            if (max_recursion_depth > 0) {
                ray_s refracted_ray;
                refracted_ray.pos = intersection.pos;
                bool total_internal_reflection = false;

                float incident_dot_normal = dot_vector3f(&ray->dir, &intersection.normal);
                if (fabs(incident_dot_normal) < EPSILON) {
                    // The ray just touches (osculates) the surface,
                    // so we simply allow it to keep going
                    refracted_ray.dir = ray->dir;
                } else {
                    bool entering_medium = incident_dot_normal < 0.0f;
                    float incident_ior;
                    float outgoing_ior;
                    if (entering_medium) {
                        incident_ior = 1.0f;
                        outgoing_ior = intersection.material.ior;
                    } else {
                        incident_ior = intersection.material.ior;
                        outgoing_ior = 1.0f;
                    }
                    total_internal_reflection =
                        get_refracted_direction(&ray->dir,
                                                &intersection.normal,
                                                incident_ior,
                                                outgoing_ior,
                                                &refracted_ray.dir);
                }

                // Slightly shift the ray's position along
                // its direction to avoid self-intersection
                nudge_ray(&refracted_ray, _NUDGE_AMOUNT);

                if (total_internal_reflection) {
                    // Ignore total internal reflection
                } else {
                    // Recurse
                    color3f_s diffuse_intensity_contribution;
                    color3f_s specular_intensity_contribution;
                    color3f_s transmissive_intensity_contribution;
                    calculate_incident_light_intensity(&refracted_ray,
                                                       scene,
                                                       render_level,
                                                       max_recursion_depth - 1,
                                                       roughness_rng_state,
                                                       &diffuse_intensity_contribution,
                                                       &specular_intensity_contribution,
                                                       &transmissive_intensity_contribution);
                    color3f_s intensity_contribution;
                    add_colors(&diffuse_intensity_contribution,
                               &specular_intensity_contribution,
                               &intensity_contribution);
                    add_colors(&intensity_contribution,
                               &transmissive_intensity_contribution,
                               &intensity_contribution);
                    transmissive_intensity->r += transmission_factor
                        * intersection.material.diffuse_color.r
                        * intensity_contribution.r;
                    transmissive_intensity->g += transmission_factor
                        * intersection.material.diffuse_color.g
                        * intensity_contribution.g;
                    transmissive_intensity->b += transmission_factor
                        * intersection.material.diffuse_color.b
                        * intensity_contribution.b;
                }
            }
        }
    } else {
        *diffuse_intensity = background_intensity;
        *specular_intensity = (color3f_s) {0.0f, 0.0f, 0.0f};
        *transmissive_intensity = (color3f_s) {0.0f, 0.0f, 0.0f};
    }
}

float calculate_camera_depth_of_point(const vector3f_s *p, const camera_s *camera) {
    // Determine the optical direction of the camera by creating
    // a ray extending from the center of the screen into the scene
    vector2f_s pos_screen = {0.0f, 0.0f};
    ray_s ray_world;
    get_camera_ray(&pos_screen, camera, &ray_world);

    // Get the vector pointing from the camera to the point
    vector3f_s diff;
    subtract_vector3f(p, &camera->pos_world, &diff);

    // Return the component of the above vector along the optical axis
    return dot_vector3f(&ray_world.dir, &diff);
}

typedef enum {
    BEHAVIOR_DIFFUSE,
    BEHAVIOR_SPECULAR,
    BEHAVIOR_TRANSMISSIVE
} intersection_behavior_t;

/**
 * Returns the distance from the camera, along the optical axis, of the
 * intersection of the given ray with the scene. When `behavior` is set
 * to `BEHAVIOR_DIFFUSE`, the distance to the first intersection is
 * returned. For `BEHAVIOR_SPECULAR`, the distance to the second intersection
 * is also added to this. This is only for specular materials, however,
 * and INFINITY is returned if the initial ray intersects a non-specular
 * material. `BEHAVIOR_TRANSMISSIVE` is not implemented.
 */
static float calculate_camera_ray_intersection_depth(const ray_s *camera_ray,
                                                     const scene_s *scene,
                                                     intersection_behavior_t behavior) {
    // Calculate the intersection of the ray with the scene
    ray_intersection_s intersection;
    bool intersects =
        get_ray_scene_intersection(camera_ray,
                                   scene,
                                   /* simulate_roughness = */ false,
                                   /* roughness_rng_state = */ NULL,
                                   &intersection);

    if (intersects) {
        float camera_depth = calculate_camera_depth_of_point(&intersection.pos, &scene->camera);

        switch (behavior) {
        case BEHAVIOR_DIFFUSE:
            return camera_depth;
        case BEHAVIOR_SPECULAR:
        // For specular depth, we allow the ray to reflect only once.
        // The rationale is that we rarely have the situation of a
        // very shiny surface reflecting another very shiny surface.
        // And even if we do, it doesn't seem to make sense to include
        // distances beyond the first bounce for depth-of-field blurring.
        float specular_factor = intersection.material.specular_factor;
        if (fabs(specular_factor) > 0.0f) {
            ray_s reflected_ray;
            reflected_ray.pos = intersection.pos;
            get_reflected_direction(&camera_ray->dir, &intersection.normal, &reflected_ray.dir);

            // Slightly shift the ray's position along
            // its direction to avoid self-intersection
            nudge_ray(&reflected_ray, _NUDGE_AMOUNT);

            ray_intersection_s intersection2;
            bool intersects2 =
                get_ray_scene_intersection(&reflected_ray,
                                           scene,
                                           /* simulate_roughness = */ false,
                                           /* roughness_rng_state = */ NULL,
                                           &intersection2);

            if (intersects2) {
                vector3f_s diff;
                subtract_vector3f(&intersection2.pos, &intersection.pos, &diff);
                return camera_depth + len_vector3f(&diff);
            } else {
                return INFINITY;
            }
        } else {
            return INFINITY;
        }
        case BEHAVIOR_TRANSMISSIVE:
            // Not implemented
            return INFINITY;
        default:
            return INFINITY;
        }
    } else {
        return INFINITY;
    }
}

typedef struct {
    const scene_s *scene;
    render_level_e render_level;
    float *diffuse_component;
    float *specular_component;
    float *transmissive_component;
    float *diffuse_depth_map;
    float *specular_depth_map;
} render_data_s;

static void *render_scene_kernel(void *arg) {
    const multithreaded_work_package_s *work_package = arg;

    size_t thread_id = work_package->thread_id;
    size_t n_pixels_per_thread = work_package->n_pixels_per_thread;
    unsigned image_width = work_package->image_width;
    unsigned image_height = work_package->image_height;

    const render_data_s *render_data = work_package->user_data;
    const scene_s *scene = render_data->scene;
    render_level_e render_level = render_data->render_level;
    float *diffuse_component = render_data->diffuse_component;
    float *specular_component = render_data->specular_component;
    float *transmissive_component = render_data->transmissive_component;
    float *diffuse_depth_map = render_data->diffuse_depth_map;
    float *specular_depth_map = render_data->specular_depth_map;

    ran1_state_s roughness_rng_state = {0};
    roughness_rng_state.idum = thread_id;

    for (size_t pixel_id = thread_id * n_pixels_per_thread;
         pixel_id < (thread_id + 1) * n_pixels_per_thread;
         pixel_id++) {
        if (pixel_id >= image_width * image_height) break;

        size_t row = pixel_id / image_width;
        size_t col = pixel_id % image_width;

        // Calculate the pixel position in screen space
        vector2f_s pos_screen;
        float dcol = 2.0f / image_width;
        float x0 = -1.0f + 0.5f * dcol;
        pos_screen.x = x0 + col * dcol;
        float drow = -2.0f / image_height;
        float y0 = 1.0f - 0.5f * drow;
        pos_screen.y = y0 + row * drow;

        // Calculate a world space ray extending from this pixel into the scene
        ray_s ray_world;
        get_camera_ray(&pos_screen, &scene->camera, &ray_world);

        // Calculate the light incident along that ray
        color3f_s diffuse_intensity;
        color3f_s specular_intensity;
        color3f_s transmissive_intensity;
        calculate_incident_light_intensity(&ray_world,
                                           scene,
                                           render_level,
                                           /* max_recursion_depth = */ 8,
                                           &roughness_rng_state,
                                           &diffuse_intensity,
                                           &specular_intensity,
                                           &transmissive_intensity);

        // Set the output images
        color_to_float4_array(&diffuse_intensity, &diffuse_component[4 * pixel_id]);
        color_to_float4_array(&specular_intensity, &specular_component[4 * pixel_id]);
        color_to_float4_array(&transmissive_intensity, &transmissive_component[4 * pixel_id]);

        // Set the depth maps
        diffuse_depth_map[pixel_id] =
            calculate_camera_ray_intersection_depth(&ray_world,
                                                    scene,
                                                    BEHAVIOR_DIFFUSE);
        specular_depth_map[pixel_id] =
            calculate_camera_ray_intersection_depth(&ray_world,
                                                    scene,
                                                    BEHAVIOR_SPECULAR);

        // Increment the number of pixels processed in a thread-safe way
        increment_n_pixels_processed(work_package->n_pixels_processed);
    }

    return NULL;
}

void render_scene(const scene_s *scene,
                  render_level_e render_level,
                  float *diffuse_component,
                  float *specular_component,
                  float *transmissive_component,
                  float *diffuse_depth_map,
                  float *specular_depth_map,
                  unsigned image_width,
                  unsigned image_height,
                  size_t n_threads) {
    render_data_s render_data = {
        scene,
        render_level,
        diffuse_component,
        specular_component,
        transmissive_component,
        diffuse_depth_map,
        specular_depth_map
    };
    run_multithreaded(render_scene_kernel, &render_data, image_width, image_height, n_threads);
}
