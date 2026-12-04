#ifndef VECTOR_H
#define VECTOR_H

#define USE_ASM_IMPLEMENTATION 1

#ifndef __ASSEMBLER__

#include "random.h"  // for ran1_state_s

typedef struct {
    float x;
    float y;
} vector2f_s;

typedef struct {
    float x;
    float y;
    float z;
} vector3f_s;

void scale_vector3f(float factor, vector3f_s *vec);
float dot_vector3f(const vector3f_s *vec1, const vector3f_s *vec2);
float len_vector3f(const vector3f_s *vec);
void normalize_vector3f(vector3f_s *vec);
void add_vector3f(const vector3f_s *vec1, const vector3f_s *vec2, vector3f_s *result);
void subtract_vector3f(const vector3f_s *vec1, const vector3f_s *vec2, vector3f_s *result);
void cross_vector3f(const vector3f_s *vec1, const vector3f_s *vec2, vector3f_s *result);
void perturb_unit_vector(vector3f_s *vec, float std, ran1_state_s *rng_state);

/**
 * Calculates the reflected direction of a ray that hits a surface with the given
 * normal from the given incident direction. The normal is appropriately flipped
 * if its direction is aligned with the incident direction, allowing an appropriate
 * reflection to be calculated when the ray is incident from either side of the surface.
 */
void get_reflected_direction(const vector3f_s *incident_dir,
                             const vector3f_s *normal,
                             vector3f_s *reflected_dir);

/**
 * Calculates the refracted direction of a ray that hits a surface with the given
 * normal from the given incident direction. The normal is appropriately flipped
 * if its direction is aligned with the incident direction, allowing an appropriate
 * refraction to be calculated when the ray is incident from either side of the
 * surface. Returns true if total internal reflection occurs, and false otherwise.
 * https://en.wikipedia.org/wiki/Snell's_law#Vector_form
 */
bool get_refracted_direction(const vector3f_s *incident_dir,
                             const vector3f_s *normal,
                             float incident_ior,
                             float outgoing_ior,
                             vector3f_s *refracted_dir);
/**
 * Rotates the given point about the x-direction by the given
 * angle using the usual right-hand rule for angular velocity.
 */
void rotate_x(vector3f_s *p, float theta);

/**
 * Similarly for the y-direction.
 */
void rotate_y(vector3f_s *p, float theta);

/**
 * Similarly for the z-direction.
 */
void rotate_z(vector3f_s *p, float theta);

#endif

#endif
