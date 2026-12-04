#ifndef MULTITHREADING_H
#define MULTITHREADING_H

#include <pthread.h>
#include <stdatomic.h>  // for atomic_size_t
#include <stddef.h>     // for size_t
#include <stdio.h>      // for printf
#include <stdlib.h>     // for malloc
#include <unistd.h>     // for sleep

/**
 * Work package struct to be passed into each thread's kernel function.
 */
typedef struct {
    size_t thread_id;
    size_t n_pixels_per_thread;
    atomic_size_t *n_pixels_processed;
    unsigned image_width;
    unsigned image_height;
    const void *user_data;
} multithreaded_work_package_s;

/**
 * Processes a read-only image using `n_threads` threads.
 */
void run_multithreaded(void *(*kernel)(void *),
                       const void *user_data,
                       unsigned image_width,
                       unsigned image_height,
                       size_t n_threads);

/**
 * Increments `n_pixels_processed` in a thread-safe way.
 * Intended to be called from inside the thread kernel functions.
 */
void increment_n_pixels_processed(atomic_size_t *n_pixels_processed);

#endif
