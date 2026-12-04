#ifndef RANDOM_H
#define RANDOM_H

#include <math.h>  // for logf

#define NTAB 32

typedef struct {
    long idum;
    long iy;
    long iv[NTAB];
} ran1_state_s;

/*
 * Function from "Numerical Recipes in C" for sampling
 * uniformly distributed numbers in the interval [0, 1].
 * Modified to be thread-safe by removing the global state.
 */
float ran1(ran1_state_s *rng_state);

/**
 * Returns two IID samples from the standard normal
 * distribution using the Box-Muller transform.
 */
void sample_from_standard_normal(float *z1, float *z2, ran1_state_s *rng_state);

#endif
