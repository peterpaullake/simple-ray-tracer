#include "filters.h"

typedef struct {
    const float *input_image;
    float *output_image;
    unsigned image_width;
    unsigned image_height;
    const void *filter_params;
} filter_data_s;

typedef struct {
    const float *depth_map;
    float focus_distance;
    float blur_radius_per_focus_difference;
    float bleed_factor;
} dof_blur_params_s;

static void *dof_blur_kernel(void *arg) {
    const multithreaded_work_package_s *work_package = arg;
    size_t thread_id = work_package->thread_id;
    size_t n_pixels_per_thread = work_package->n_pixels_per_thread;

    const filter_data_s *filter_data = work_package->user_data;
    const float *input_image = filter_data->input_image;
    float *output_image = filter_data->output_image;
    unsigned image_width = filter_data->image_width;
    unsigned image_height = filter_data->image_height;

    const dof_blur_params_s *filter_params = filter_data->filter_params;
    const float *depth_map = filter_params->depth_map;
    float focus_distance = filter_params->focus_distance;
    float blur_radius_per_focus_difference =
        filter_params->blur_radius_per_focus_difference;
    float bleed_factor = filter_params->bleed_factor;

    for (size_t pixel_id = thread_id * n_pixels_per_thread;
         pixel_id < (thread_id + 1) * n_pixels_per_thread;
         pixel_id++) {
        if (pixel_id >= image_width * image_height) break;

        float pixel_focus_difference = fabs(depth_map[pixel_id] - focus_distance);
        bool bypass_blur = false;
        float blur_radius;
        if (isinf(depth_map[pixel_id])) {
            bypass_blur = true;
        } else {
            // Determine how much to blur this pixel depending on how out of focus it is
            float min_blur_radius = 0.01f;
            float max_blur_radius = 80.0f;
            blur_radius = blur_radius_per_focus_difference * pixel_focus_difference;
            if (blur_radius < min_blur_radius) {
                bypass_blur = true;
            } else if (blur_radius > max_blur_radius) {
                blur_radius = max_blur_radius;
            }
        }

        if (bypass_blur) {
            output_image[4 * pixel_id + 0] = input_image[4 * pixel_id + 0];
            output_image[4 * pixel_id + 1] = input_image[4 * pixel_id + 1];
            output_image[4 * pixel_id + 2] = input_image[4 * pixel_id + 2];
            output_image[4 * pixel_id + 3] = 1.0f;
        } else {
            int rounded_blur_radius = (int) roundf(blur_radius);
            size_t row = pixel_id / image_width;
            size_t col = pixel_id % image_width;

            color3f_s color_sum = {0.0f, 0.0f, 0.0f};
            float normalizing_constant = 0.0f;

            for (int drow = -rounded_blur_radius; drow <= rounded_blur_radius; drow++) {
                for (int dcol = -rounded_blur_radius; dcol <= rounded_blur_radius; dcol++) {
                    int new_row = (int) row + drow;
                    int new_col = (int) col + dcol;

                    // Don't go off the edge of the image
                    if (new_row < 0 || new_row >= image_height) continue;
                    if (new_col < 0 || new_col >= image_width) continue;

                    size_t new_pixel_id = new_row * image_width + new_col;
                    float contribution_weight;
                    float new_pixel_focus_difference =
                        fabs(depth_map[new_pixel_id] - focus_distance);
                    if (new_pixel_focus_difference >= pixel_focus_difference) {
                        // Completely include contributions from pixels that
                        // are at least as out of focus as the current one
                        contribution_weight = 1.0f;
                    } else {
                        // Otherwise, temper the contribution from this
                        // pixel, especially if it's very sharply in focus
                        contribution_weight =
                            bleed_factor * new_pixel_focus_difference / pixel_focus_difference;
                    }

                    float r2 = drow * drow + dcol * dcol;
                    float sigma2 = -blur_radius * blur_radius / logf(1e-2f);
                    float gaussian_weight = expf(-r2 / sigma2);
                    float weight = contribution_weight * gaussian_weight;
                    color_sum.r += weight * input_image[4 * new_pixel_id + 0];
                    color_sum.g += weight * input_image[4 * new_pixel_id + 1];
                    color_sum.b += weight * input_image[4 * new_pixel_id + 2];
                    normalizing_constant += weight;
                }
            }

            output_image[4 * pixel_id + 0] = color_sum.r / normalizing_constant;
            output_image[4 * pixel_id + 1] = color_sum.g / normalizing_constant;
            output_image[4 * pixel_id + 2] = color_sum.b / normalizing_constant;
            output_image[4 * pixel_id + 3] = 1.0f;

        }

        // Increment the number of pixels processed in a thread-safe way
        increment_n_pixels_processed(work_package->n_pixels_processed);
    }

    return NULL;
}

void apply_dof_blur(const float *input_image,
                    const float *depth_map,
                    float *output_image,
                    float focus_distance,
                    float blur_radius_per_focus_difference,
                    float bleed_factor,
                    unsigned image_width,
                    unsigned image_height,
                    size_t n_threads) {
    dof_blur_params_s filter_params = {
        depth_map,
        focus_distance,
        blur_radius_per_focus_difference,
        bleed_factor
    };
    filter_data_s filter_data = {
        input_image,
        output_image,
        image_width,
        image_height,
        &filter_params
    };
    run_multithreaded(dof_blur_kernel, &filter_data, image_width, image_height, n_threads);
}
