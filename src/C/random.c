#include "random.h"

#define IA 16807
#define IM 2147483647
#define AM (1.0/IM)
#define IQ 127773
#define IR 2836
#define NDIV (1+(IM-1)/NTAB)
#define EPS 1.2e-7
#define RNMX (1.0-EPS)

float ran1(ran1_state_s *rng_state) {
    int j;
    long k;
    float temp;
    if (rng_state->idum <= 0 || !rng_state->iy) {  // Initialize.
        if (-(rng_state->idum) < 1) rng_state->idum=1;  // Be sure to prevent idum = 0.
        else rng_state->idum = -(rng_state->idum);
        for (j=NTAB+7;j>=0;j--) {  // Load the shuffle table (after 8 warm-ups).
            k=(rng_state->idum)/IQ;
            rng_state->idum=IA*(rng_state->idum-k*IQ)-IR*k;
            if (rng_state->idum < 0) rng_state->idum += IM;
            if (j < NTAB) rng_state->iv[j] = rng_state->idum;
        }
        rng_state->iy=rng_state->iv[0];
    }
    k=(rng_state->idum)/IQ;  // Start here when not initializing.
    // Compute idum=(IArng_state->idum) % IM without over flows by Schrage’s method.
    rng_state->idum=IA*(rng_state->idum-k*IQ)-IR*k;
    if (rng_state->idum < 0) rng_state->idum += IM;
    j=rng_state->iy/NDIV;  // Will be in the range 0..NTAB-1.
    rng_state->iy=rng_state->iv[j];  // Output previously stored value and refill the shuffle table.
    rng_state->iv[j] = rng_state->idum;
    if ((temp=AM*rng_state->iy) > RNMX) return RNMX;  // Because users don’t expect endpoint values.
    else return temp;
}

void sample_from_standard_normal(float *z1, float *z2, ran1_state_s *rng_state) {
    float u1 = ran1(rng_state);
    float u2 = ran1(rng_state);
    if (u1 == 0.0f) {
        // In the unlikely event that `u1` is zero, we simply
        // sample again to avoid breaking the `logf` call below
        sample_from_standard_normal(z1, z2, rng_state);
    } else {
        float r = sqrtf(-2.0f * logf(u1));
        float theta = 2.0f * M_PI * u2;
        *z1 = r * cosf(theta);
        *z2 = r * sinf(theta);
    }
}
