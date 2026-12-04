#include "multithreading.h"

// TODO: do error handling
void run_multithreaded(void *(*kernel)(void *),
                       const void *user_data,
                       unsigned image_width,
                       unsigned image_height,
                       size_t n_threads) {
    size_t n_pixels = image_width * image_height;
    size_t n_pixels_per_thread = n_pixels / n_threads;
    atomic_size_t n_pixels_processed = 0;

    // If the number of pixels doesn't divide cleanly into the number of
    // threads, add one more pixel per thread to accomodate all pixels
    if (n_pixels % n_threads != 0) n_pixels_per_thread++;

    pthread_t *threads = malloc(n_threads * sizeof(pthread_t));
    multithreaded_work_package_s *work_packages =
        malloc(n_threads * sizeof(multithreaded_work_package_s));

    // Create and run the threads
    for (size_t thread_id = 0; thread_id < n_threads; thread_id++) {
        work_packages[thread_id].thread_id = thread_id;
        work_packages[thread_id].n_pixels_per_thread = n_pixels_per_thread;
        work_packages[thread_id].n_pixels_processed = &n_pixels_processed;
        work_packages[thread_id].image_width = image_width;
        work_packages[thread_id].image_height = image_height;
        work_packages[thread_id].user_data = user_data;
        pthread_create(&threads[thread_id], NULL, kernel, &work_packages[thread_id]);
    }

    while (true) {
        size_t n = atomic_load(&n_pixels_processed);
        printf("Processed %.2f%% of pixels...\n", (float) n / (float) n_pixels * 100.0f);
        sleep(1);
        if (n >= n_pixels) break;
    }

    // Block the host thread until all the above threads have terminated
    for (size_t thread_id = 0; thread_id < n_threads; thread_id++) {
        pthread_join(threads[thread_id], NULL);
    }

    free(work_packages);
    free(threads);
}

void increment_n_pixels_processed(atomic_size_t *n_pixels_processed) {
    atomic_fetch_add(n_pixels_processed, 1);
}
