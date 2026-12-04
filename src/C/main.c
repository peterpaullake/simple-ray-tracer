#include <assert.h>
#include <stdbool.h>
#include <stddef.h>    // for size_t
#include <stdint.h>    // for uint32_t
#include <stdio.h>     // for printf
#include <stdlib.h>    // for malloc
#include <sys/stat.h>  // for stat

#include "color.h"
#include "filters.h"
#include "png_utils.h"
#include "render.h"
#include "scene.h"
#include "scene_utils.h"
#include "vector.h"

static void populate_low_angle_camera(unsigned image_width,
                                      unsigned image_height,
                                      camera_s *camera) {
    camera->horizontal_fov = 20.0f / 180.0f * M_PI;
    camera->aspect_ratio = (float) image_height / (float) image_width;
    camera->pos_world = (vector3f_s) {1.0f, -2.87345f, 1.106215f};
    camera->rot_world = (vector3f_s) {-17.0f / 180.0f * M_PI,
                                      0.0f / 180.0f * M_PI,
                                      25.0f / 180.0f * M_PI};
}

static void populate_high_angle_camera(unsigned image_width,
                                       unsigned image_height,
                                       camera_s *camera) {
    camera->horizontal_fov = 12.0f / 180.0f * M_PI;
    camera->aspect_ratio = (float) image_height / (float) image_width;
    camera->pos_world = (vector3f_s) {-6.0f, -3.3f, 6.7f};
    camera->rot_world = (vector3f_s) {-45.4f / 180.0f * M_PI,
                                      0.0f / 180.0f * M_PI,
                                      -60.0f / 180.0f * M_PI};
}

static void populate_balls(const material_s **materials,
                           size_t n_balls,
                           float height,
                           scene_s *scene) {
    const bool hollow = false;
    scene->n_spheres = hollow ? 2 * n_balls : n_balls;
    scene->spheres = malloc(scene->n_spheres * sizeof(sphere_s));
    for (size_t ball_id = 0; ball_id < n_balls; ball_id++) {
        float x_first = -0.8f;
        float x_last = 0.0f;
        float x = x_first + (float) ball_id / ((float) n_balls - 1.0f) * (x_last - x_first);
        scene->spheres[ball_id].pos.x = x;
        scene->spheres[ball_id].pos.y = 0.0f;
        scene->spheres[ball_id].pos.z = 0.1f + height;
        scene->spheres[ball_id].radius = 0.1f;
        scene->spheres[ball_id].flipped_normals = false;
        scene->spheres[ball_id].material = materials[ball_id];

        // Add the center sphere if needed
        if (hollow) {
            scene->spheres[n_balls + ball_id].pos.x = x;
            scene->spheres[n_balls + ball_id].pos.y = 0.0f;
            scene->spheres[n_balls + ball_id].pos.z = 0.105f;
            scene->spheres[n_balls + ball_id].radius = 0.99f * scene->spheres[ball_id].radius;
            scene->spheres[n_balls + ball_id].flipped_normals = true;
            scene->spheres[n_balls + ball_id].material = scene->spheres[ball_id].material;
        }
    }
}

static void populate_floor_quad(const material_s *material, scene_s *scene) {
    scene->n_quads = 1;
    scene->quads = malloc(scene->n_quads * sizeof(quad_s));
    scene->quads[0].p1 = (vector3f_s) {-3.0f, -7.90158f, 0.0f};
    scene->quads[0].p2 = (vector3f_s) {-3.0f, 1.8f, 0.0f};
    scene->quads[0].p3 = (vector3f_s) {3.0f, 1.8f, 0.0f};
    scene->quads[0].p4 = (vector3f_s) {3.0f, -7.90158f, 0.0f};
    scene->quads[0].normal = (vector3f_s) {0.0f, 0.0f, 1.0f};
    scene->quads[0].material = material;
}

static void populate_stained_glass(scene_s *scene) {
    scene->n_image_quads = 1;
    scene->image_quads = malloc(scene->n_image_quads * sizeof(image_quad_s));
    populate_texture_from_png("textures/stained-glass-2/"
                              "Chartres_RosetteNord_121_DSC08241-small.png",
                              &scene->image_quads[0].diffuse_texture);
    populate_texture_from_png("textures/stained-glass-2/"
                              "Chartres_RosetteNord_121_DSC08241-auxiliary-small.png",
                              &scene->image_quads[0].auxiliary_texture);
    float aspect_ratio =
        (float) scene->image_quads[0].diffuse_texture.height /
        (float) scene->image_quads[0].diffuse_texture.width;
    float height = 6.0f;
    float width = height / aspect_ratio;
    scene->image_quads[0].p1 = (vector3f_s) {width / 2.0f, 0.9f, 0.0f};
    scene->image_quads[0].p2 = (vector3f_s) {width / 2.0f, 0.9f, height};
    scene->image_quads[0].p3 = (vector3f_s) {-width / 2.0f, 0.9f, height};
    scene->image_quads[0].p4 = (vector3f_s) {-width / 2.0f, 0.9f, 0.0f};
    scene->image_quads[0].normal = (vector3f_s) {0.0f, -1.0f, 0.0f};
}

static void populate_checkerboard(float tile_height,
                                  const material_s *black_material,
                                  const material_s *white_material,
                                  scene_s *scene) {
    init_checkerboard(scene->checkerboard,
                      /* tile_width = */ 0.2f,
                      tile_height,
                      /* spacing_factor = */ 0.95f,
                      black_material,
                      white_material);
}

static void populate_lights(size_t n_lights_per_sphere, scene_s *scene) {
    size_t n_light_spheres = 2;
    scene->n_lights = n_light_spheres * n_lights_per_sphere;
    scene->lights = malloc(scene->n_lights * sizeof(light_s));

    sphere_s light_sphere1 = {/* pos = */ {0.1646f, 11.561f, 0.9f}, /* radius = */ 2.5f};
    float brightness1 = 7.0f / n_lights_per_sphere;
    ran1_state_s rng_state = {0};
    populate_lights_on_sphere(&light_sphere1,
                              brightness1,
                              scene->lights,
                              n_lights_per_sphere,
                              &rng_state);

    sphere_s light_sphere2 = {/* pos = */ {1.0854f, -8.3109f, 4.0f}, /* radius = */ 4.0f};
    float brightness2 = 0.25f / n_lights_per_sphere;
    populate_lights_on_sphere(&light_sphere2,
                              brightness2,
                              &scene->lights[n_lights_per_sphere],
                              n_lights_per_sphere,
                              &rng_state);
}

static bool directory_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

typedef enum {
    DOF_MODE_NONE,
    DOF_MODE_SINGLE_COMPONENT,
    DOF_MODE_MULTI_COMPONENT
} dof_mode_e;

static void save_float4_image_to_png(const float *input_image,
                                     unsigned width,
                                     unsigned height,
                                     const char *dir_path,
                                     const char *filename) {
    const size_t max_str_len = 512;
    char output_path[max_str_len];
    snprintf(output_path, max_str_len, "%s/%s", dir_path, filename);

    uint32_t *output_image = malloc(width * height * sizeof(uint32_t));
    float4_image_to_uint32(input_image,
                           output_image,
                           width,
                           height);
    save_png(output_image, width, height, output_path);
}

static void render_scene_to_directory(const scene_s *scene,
                                      render_level_e render_level,
                                      dof_mode_e dof_mode,
                                      float focus_distance,
                                      float blur_radius_per_focus_difference,
                                      unsigned image_width,
                                      unsigned image_height,
                                      size_t n_threads,
                                      const char *dir_path,
                                      size_t frame_id) {
    const size_t max_str_len = 512;
    char full_dir_path[max_str_len];
    sprintf(full_dir_path, "%s/%.5lu", dir_path, frame_id);

    printf("Rendering to directory %s\n", full_dir_path);
    if (!directory_exists(dir_path)) {
        printf("Directory doesn't exist. Creating it\n");

        // Request the widest possible permissions, which
        // are then restricted by the process's umask
        // https://man7.org/linux/man-pages/man2/mkdir.2.html
        mkdir(dir_path, 0777);
    }
    if(!directory_exists(full_dir_path)) mkdir(full_dir_path, 0777);

    float *diffuse_component = malloc(4 * image_width * image_height * sizeof(float));
    float *specular_component = malloc(4 * image_width * image_height * sizeof(float));
    float *transmissive_component = malloc(4 * image_width * image_height * sizeof(float));
    float *diffuse_depth_map = malloc(image_width * image_height * sizeof(float));
    float *specular_depth_map = malloc(image_width * image_height * sizeof(float));
    render_scene(scene,
                 render_level,
                 diffuse_component,
                 specular_component,
                 transmissive_component,
                 diffuse_depth_map,
                 specular_depth_map,
                 image_width,
                 image_height,
                 n_threads);

    float *rendered_image = malloc(4 * image_width * image_height * sizeof(float));
    for (size_t i = 0; i < 4 * image_width * image_height; i++) {
        if (i % 4 == 3) {
            rendered_image[i] = 1.0f;
        } else {
            rendered_image[i] =
                diffuse_component[i] +
                specular_component[i] +
                transmissive_component[i];
        }
    }

    float *filtered_diffuse_component = NULL;
    float *filtered_specular_component = NULL;
    float *filtered_transmissive_component = NULL;
    float *filtered_image = NULL;

    if (dof_mode == DOF_MODE_NONE) {
        // Don't do any DOF blurring
    } else if (dof_mode == DOF_MODE_SINGLE_COMPONENT) {
        filtered_image = malloc(4 * image_width * image_height * sizeof(float));
        apply_dof_blur(rendered_image,
                       diffuse_depth_map,
                       filtered_image,
                       focus_distance,
                       blur_radius_per_focus_difference,
                       /* bleed_factor = */ 0.2f,
                       image_width,
                       image_height,
                       n_threads);
    } else if (dof_mode == DOF_MODE_MULTI_COMPONENT) {
        filtered_diffuse_component = malloc(4 * image_width * image_height * sizeof(float));
        filtered_specular_component = malloc(4 * image_width * image_height * sizeof(float));
        filtered_transmissive_component = malloc(4 * image_width * image_height * sizeof(float));
        filtered_image = malloc(4 * image_width * image_height * sizeof(float));

        apply_dof_blur(diffuse_component,
                       diffuse_depth_map,
                       filtered_diffuse_component,
                       focus_distance,
                       blur_radius_per_focus_difference,
                       /* bleed_factor = */ 0.9f,  // 0.2f
                       image_width,
                       image_height,
                       n_threads);
        apply_dof_blur(specular_component,
                       specular_depth_map,
                       filtered_specular_component,
                       focus_distance,
                       blur_radius_per_focus_difference / 5.0f,
                       /* bleed_factor = */ 0.9f,
                       image_width,
                       image_height,
                       n_threads);
        apply_dof_blur(transmissive_component,
                       diffuse_depth_map,
                       filtered_transmissive_component,
                       focus_distance,
                       blur_radius_per_focus_difference,
                       /* bleed_factor = */ 0.9f,  // 0.2f,
                       image_width,
                       image_height,
                       n_threads);
        for (size_t i = 0; i < 4 * image_width * image_height; i++) {
            if (i % 4 == 3) {
                filtered_image[i] = 1.0f;
            } else {
                filtered_image[i] =
                    filtered_diffuse_component[i] +
                    filtered_specular_component[i] +
                    filtered_transmissive_component[i];
            }
        }
    } else {
        assert(false);
    }

    save_float4_image_to_png(diffuse_component,
                             image_width,
                             image_height,
                             full_dir_path,
                             "diffuse_component.png");
    save_float4_image_to_png(specular_component,
                             image_width,
                             image_height,
                             full_dir_path,
                             "specular_component.png");
    save_float4_image_to_png(transmissive_component,
                             image_width,
                             image_height,
                             full_dir_path,
                             "transmissive_component.png");
    save_float4_image_to_png(rendered_image,
                             image_width,
                             image_height,
                             full_dir_path,
                             "rendered_image.png");

    if (filtered_diffuse_component)
        save_float4_image_to_png(filtered_diffuse_component,
                                 image_width,
                                 image_height,
                                 full_dir_path,
                                 "filtered_diffuse_component.png");
    if (filtered_specular_component)
        save_float4_image_to_png(filtered_specular_component,
                                 image_width,
                                 image_height,
                                 full_dir_path,
                                 "filtered_specular_component.png");
    if (filtered_transmissive_component)
        save_float4_image_to_png(filtered_transmissive_component,
                                 image_width,
                                 image_height,
                                 full_dir_path,
                                 "filtered_transmissive_component.png");
    if (filtered_image)
        save_float4_image_to_png(filtered_image,
                                 image_width,
                                 image_height,
                                 full_dir_path,
                                 "filtered_image.png");

    free(filtered_image);
    free(filtered_transmissive_component);
    free(filtered_specular_component);
    free(filtered_diffuse_component);
    free(rendered_image);
    free(specular_depth_map);
    free(diffuse_depth_map);
    free(transmissive_component);
    free(specular_component);
    free(diffuse_component);
}

const unsigned IMAGE_WIDTH = 1920;
const unsigned IMAGE_HEIGHT = 1080;

// Create some global materials
const material_s DIFFUSE_MATERIAL = {
    /* diffuse_factor = */ 1.0f,
    /* diffuse_color = */ (color3f_s) {0.8, 0.7f, 0.7f},
    /* specular_factor = */ 0.15f,
    /* transmission_factor = */ 0.0f,
    /* roughness = */ 0.0f,
    /* ior = */ 1.0f
};
const material_s SHINY_MATERIAL = {
    /* diffuse_factor = */ 0.1f,  // 0.5f
    /* diffuse_color = */ (color3f_s) {0.8, 0.8f, 0.8f},
    /* specular_factor = */ 1.0f,
    /* transmission_factor = */ 0.0f,
    /* roughness = */ 0.0f,
    /* ior = */ 1.0f
};
const material_s TINTED_CLEAR_MATERIAL = {
    /* diffuse_factor = */ 0.05f,
    /* diffuse_color = */ (color3f_s) {0.95, 0.7f, 0.95f},
    /* specular_factor = */ 0.3f,
    /* transmission_factor = */ 1.0f,
    /* roughness = */ 0.0f,
    /* ior = */ 1.05f
};
const material_s COLORED_DIFFUSE_MATERIAL = {
    /* diffuse_factor = */ 1.0f,
    /* diffuse_color = */ (color3f_s) {0.0, 0.8f, 0.8f},
    /* specular_factor = */ 0.15f,
    /* transmission_factor = */ 0.0f,
    /* roughness = */ 0.0f,
    /* ior = */ 1.0f
};
const material_s DARK_DIFFUSE_MATERIAL = {
    /* diffuse_factor = */ 1.0f,
    /* diffuse_color = */ (color3f_s) {0.1, 0.1f, 0.1f},
    /* specular_factor = */ 0.0f,
    /* transmission_factor = */ 0.0f,
    /* roughness = */ 0.0f,
    /* ior = */ 1.0f
};

static void render_unshaded() {
    // Create a scene
    scene_s scene;

    // Add a camera to the scene
    populate_low_angle_camera(IMAGE_WIDTH, IMAGE_HEIGHT, &scene.camera);

    // Add balls to the scene
    const material_s *ball_materials[] = {
        &DIFFUSE_MATERIAL,
        &SHINY_MATERIAL,
        &TINTED_CLEAR_MATERIAL,
        &COLORED_DIFFUSE_MATERIAL
    };
    const float checkerboard_tile_height = 0.01f;
    populate_balls(ball_materials,
                   /* n_balls = */ 4,
                   /* height = */ checkerboard_tile_height / 2.0f,
                   &scene);

    scene.quads = NULL;
    scene.n_quads = 0;

    scene.image_quads = NULL;
    scene.n_image_quads = 0;

    scene.checkerboard = NULL;

    scene.lights = NULL;
    scene.n_lights = 0;

    // Find the optical depth of the third sphere
    float focus_distance = calculate_camera_depth_of_point(&scene.spheres[2].pos, &scene.camera);

    // Render the scene
    render_scene_to_directory(&scene,
                              RENDER_LEVEL_UNSHADED,
                              DOF_MODE_NONE,
                              focus_distance,
                              /* blur_radius_per_focus_difference = */ 0.0f,
                              IMAGE_WIDTH,
                              IMAGE_HEIGHT,
                              /* n_threads = */ 128,
                              /* dir_path = */ "output/unshaded",
                              /* frame_id = */ 0);

    // Free resources
    free(scene.spheres);
}

static void render_lambertian_no_shadows() {
    // Create a scene
    scene_s scene;

    // Add a camera to the scene
    populate_low_angle_camera(IMAGE_WIDTH, IMAGE_HEIGHT, &scene.camera);

    // Add balls to the scene
    const material_s *ball_materials[] = {
        &DIFFUSE_MATERIAL,
        &SHINY_MATERIAL,
        &TINTED_CLEAR_MATERIAL,
        &COLORED_DIFFUSE_MATERIAL
    };
    const float checkerboard_tile_height = 0.01f;
    populate_balls(ball_materials,
                   /* n_balls = */ 4,
                   /* height = */ checkerboard_tile_height / 2.0f,
                   &scene);

    scene.quads = NULL;
    scene.n_quads = 0;

    scene.image_quads = NULL;
    scene.n_image_quads = 0;

    scene.checkerboard = NULL;

    // Add lights to the scene
    populate_lights(/* n_lights_per_sphere = */ 4, &scene);

    // Find the optical depth of the third sphere
    float focus_distance = calculate_camera_depth_of_point(&scene.spheres[2].pos, &scene.camera);

    // Render the scene
    render_scene_to_directory(&scene,
                              RENDER_LEVEL_LAMBERTIAN_NO_SHADOWS,
                              DOF_MODE_NONE,
                              focus_distance,
                              /* blur_radius_per_focus_difference = */ 0.0f,
                              IMAGE_WIDTH,
                              IMAGE_HEIGHT,
                              /* n_threads = */ 128,
                              /* dir_path = */ "output/lambertian-no-shadows",
                              /* frame_id = */ 0);

    // Free resources
    free(scene.lights);
    free(scene.spheres);
}

static void render_depth_maps() {
}

typedef enum {
    CAMERA_ANGLE_LOW,
    CAMERA_ANGLE_HIGH
} camera_angle_e;

static void render_full(camera_angle_e camera_angle, bool rough_checkerboard) {
    // Create a scene
    scene_s scene;

    // Add a camera to the scene
    switch (camera_angle) {
    case CAMERA_ANGLE_LOW:
        populate_low_angle_camera(IMAGE_WIDTH, IMAGE_HEIGHT, &scene.camera);
        break;
    case CAMERA_ANGLE_HIGH:
        populate_high_angle_camera(IMAGE_WIDTH, IMAGE_HEIGHT, &scene.camera);
        break;
    default:
        assert(false);
    }

    // Add balls to the scene
    const material_s *ball_materials[] = {
        &DIFFUSE_MATERIAL,
        &SHINY_MATERIAL,
        &TINTED_CLEAR_MATERIAL,
        &COLORED_DIFFUSE_MATERIAL
    };
    const float checkerboard_tile_height = 0.01f;
    populate_balls(ball_materials,
                   /* n_balls = */ 4,
                   /* height = */ checkerboard_tile_height / 2.0f,
                   &scene);

    // Add a floor quad to the scene
    populate_floor_quad(&DARK_DIFFUSE_MATERIAL, &scene);

    // Add stained glass to the scene
    populate_stained_glass(&scene);

    // Add the checkerboard to the scene
    checkerboard_s checkerboard;
    scene.checkerboard = &checkerboard;
    material_s white_checkerboard_material = SHINY_MATERIAL;
    if (rough_checkerboard) white_checkerboard_material.roughness = 0.001f;
    populate_checkerboard(checkerboard_tile_height,
                          &DIFFUSE_MATERIAL,
                          &white_checkerboard_material,
                          &scene);

    // Add lights to the scene
    if (camera_angle == CAMERA_ANGLE_LOW)
        populate_lights(/* n_lights_per_sphere = */ 4, &scene);
    else
        populate_lights(/* n_lights_per_sphere = */ 7, &scene);

    // Find the optical depth of the third sphere
    float focus_distance = calculate_camera_depth_of_point(&scene.spheres[2].pos, &scene.camera);

    // Render the scene
    float blur_radius_per_focus_difference = (camera_angle == CAMERA_ANGLE_LOW ? 40.0f : 15.0f);
    const char *dir_path =
        (camera_angle == CAMERA_ANGLE_LOW) ? "output/full_low_angle" : "output/full_high_angle";
    render_scene_to_directory(&scene,
                              RENDER_LEVEL_FULL,
                              DOF_MODE_SINGLE_COMPONENT,
                              focus_distance,
                              blur_radius_per_focus_difference,
                              IMAGE_WIDTH,
                              IMAGE_HEIGHT,
                              /* n_threads = */ 128,
                              dir_path,
                              /* frame_id = */ 0);

    // Free resources
    free(scene.lights);
    for (size_t i = 0; i < scene.n_image_quads; i++) {
        free_texture(&scene.image_quads[i].auxiliary_texture);
        free_texture(&scene.image_quads[i].diffuse_texture);
    }
    free(scene.image_quads);
    free(scene.quads);
    free(scene.spheres);
}

static bool read_array_from_file(const char *filepath, float* array, size_t array_size) {
    FILE *fp = fopen(filepath, "r");

    if (!fp) {
        fprintf(stderr, "Can't open file %s\n", filepath);
        return false;
    }

    const size_t N = 1024;
    char line[N];
    char number[N];
    size_t number_id = 0;

    // Go through the file line-by-line
    while (fgets(line, sizeof(line), fp) != NULL) {
        // Go through each space-separated number in the file
        size_t j = 0;
        for (size_t i = 0; i < N; i++) {
            char c = line[i];

            if (c == '\0') break;
            if (c == ' ' || c == '\n') {
                if (j == 0){
                    fprintf(stderr, "Empty number found in %s\n", filepath);
                    fclose(fp);
                    return false;
                }

                number[j] = '\0';
                j = 0;

                if (number_id >= array_size) {
                    fprintf(stderr, "Too many numbers in %s\n", filepath);
                    fclose(fp);
                    return false;
                }

                // Save the number
                float x;
                sscanf(number, "%f", &x);
                array[number_id] = x;
                number_id++;
            } else {
                bool is_negative = c == '-';
                bool is_digit = c >= '0' && c <= '9';
                bool is_decimal = c == '.';
                if (!is_negative && !is_digit && !is_decimal) {
                    fprintf(stderr, "Invalid character found in %s\n", filepath);
                    fclose(fp);
                    return false;
                }
                number[j] = c;
                j++;
            }
        }
    }

    fclose(fp);
    return true;
}

static float lerp(float x, float x0, float y0, float x1, float y1) {
    float t = (x - x0) / (x1 - x0);
    return y0 + t * (y1 - y0);
}

static float lerp2(float x, float x0, float y0, float x1, float y1) {
    float t = (x - x0) / (x1 - x0);
    return y0 + t * t * (y1 - y0);
}

static void render_full_animated() {
    // Create a scene
    scene_s scene;

    // Add a camera to the scene
    populate_low_angle_camera(IMAGE_WIDTH, IMAGE_HEIGHT, &scene.camera);

    // Add balls to the scene
    const material_s *ball_materials[] = {
        &DIFFUSE_MATERIAL,
        &SHINY_MATERIAL,
        &TINTED_CLEAR_MATERIAL,
        &COLORED_DIFFUSE_MATERIAL
    };
    const float checkerboard_tile_height = 0.01f;
    populate_balls(ball_materials,
                   /* n_balls = */ 4,
                   /* height = */ checkerboard_tile_height / 2.0f,
                   &scene);

    // Add a floor quad to the scene
    populate_floor_quad(&DARK_DIFFUSE_MATERIAL, &scene);

    // Add stained glass to the scene
    populate_stained_glass(&scene);

    // Add the checkerboard to the scene
    checkerboard_s checkerboard;
    scene.checkerboard = &checkerboard;
    populate_checkerboard(checkerboard_tile_height, &DIFFUSE_MATERIAL, &SHINY_MATERIAL, &scene);

    // Add lights to the scene
    populate_lights(/* n_lights_per_sphere = */ 4, &scene);

    const size_t n_frames = 240;  // XXX don't hard-code
    float *camera_horizontal_fovs = malloc(n_frames * sizeof(float));
    float *camera_rotations = malloc(3 * n_frames * sizeof(float));
    float *focus_target_positions = malloc(3 * n_frames * sizeof(float));

    read_array_from_file("blender/camera_horizontal_fovs.txt", camera_horizontal_fovs, n_frames);
    read_array_from_file("blender/camera_rotations.txt", camera_rotations, 3 * n_frames);
    read_array_from_file("blender/focus_target_positions.txt", focus_target_positions, 3 * n_frames);

    for (size_t frame_id = 0; frame_id < n_frames; frame_id++) {
        vector3f_s camera_rot_world;
        camera_rot_world.x = camera_rotations[3 * frame_id + 0];
        camera_rot_world.y = camera_rotations[3 * frame_id + 1];
        camera_rot_world.z = camera_rotations[3 * frame_id + 2];

        // Account for the different orientation convention used by Blender
        camera_rot_world.x -= M_PI / 2.0f;

        // Update the camera
        scene.camera.horizontal_fov = camera_horizontal_fovs[frame_id];
        scene.camera.rot_world = camera_rot_world;

        // Find the optical depth of the focus target
        vector3f_s focus_target_pos;
        focus_target_pos.x = focus_target_positions[3 * frame_id + 0];
        focus_target_pos.y = focus_target_positions[3 * frame_id + 1];
        focus_target_pos.z = focus_target_positions[3 * frame_id + 2];
        float focus_distance = calculate_camera_depth_of_point(&focus_target_pos, &scene.camera);

        // The amount of DOF blur should be small when the
        // camera is zoomed out and get larger as it zooms in
        float blur_radius_per_focus_difference =
            lerp2(scene.camera.horizontal_fov,
                  45.8158f / 180.0f * M_PI, 2.0f,
                  20.0f / 180.0f * M_PI, 40.0f);

        // Render the scene
        printf("Rendering frame %.5lu\n", frame_id);
        render_scene_to_directory(&scene,
                                  RENDER_LEVEL_FULL,
                                  DOF_MODE_SINGLE_COMPONENT,
                                  focus_distance,
                                  blur_radius_per_focus_difference,
                                  IMAGE_WIDTH,
                                  IMAGE_HEIGHT,
                                  /* n_threads = */ 128,
                                  /* dir_path = */ "output/full_animated",
                                  frame_id);
    }

    // Free resources
    free(focus_target_positions);
    free(camera_rotations);
    free(camera_horizontal_fovs);
    free(scene.lights);
    for (size_t i = 0; i < scene.n_image_quads; i++) {
        free_texture(&scene.image_quads[i].auxiliary_texture);
        free_texture(&scene.image_quads[i].diffuse_texture);
    }
    free(scene.image_quads);
    free(scene.quads);
    free(scene.spheres);
}

int main() {
    if (!directory_exists("output")) {
        fprintf(stderr, "Directory \"output\" not found\n");
        return 1;
    }

    // render_unshaded();
    // render_lambertian_no_shadows();
    render_full(CAMERA_ANGLE_HIGH, /* rough_checkerboard = */ true);
    render_full(CAMERA_ANGLE_LOW, /* rough_checkerboard = */ true);
    // render_full(CAMERA_ANGLE_LOW, /* rough_checkerboard = */ false);
    // render_full_animated();
    return 0;
}
