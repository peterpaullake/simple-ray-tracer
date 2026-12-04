#include "vector.h"

#if !USE_ASM_IMPLEMENTATION

#include <math.h>  // for sqrtf

void scale_vector3f(float factor, vector3f_s *vec) {
    vec->x *= factor;
    vec->y *= factor;
    vec->z *= factor;
}

float dot_vector3f(const vector3f_s *vec1, const vector3f_s *vec2) {
    return vec1->x * vec2->x + vec1->y * vec2->y + vec1->z * vec2->z;
}

float len_vector3f(const vector3f_s *vec) {
    return sqrtf(dot_vector3f(vec, vec));
}

void normalize_vector3f(vector3f_s *vec) {
    float norm = len_vector3f(vec);
    scale_vector3f(1.0f / norm, vec);
}

void add_vector3f(const vector3f_s *vec1, const vector3f_s *vec2, vector3f_s *result) {
    result->x = vec1->x + vec2->x;
    result->y = vec1->y + vec2->y;
    result->z = vec1->z + vec2->z;
}

void subtract_vector3f(const vector3f_s *vec1, const vector3f_s *vec2, vector3f_s *result) {
    result->x = vec1->x - vec2->x;
    result->y = vec1->y - vec2->y;
    result->z = vec1->z - vec2->z;
}

void cross_vector3f(const vector3f_s *vec1, const vector3f_s *vec2, vector3f_s *result) {
    result->x = vec1->y * vec2->z - vec1->z * vec2->y;
    result->y = -vec1->x * vec2->z + vec1->z * vec2->x;
    result->z = vec1->x * vec2->y - vec1->y * vec2->x;
}

/*
 * Given a unit vector `vec1`, sets `vec2` and `vec3` to be unit
 * vectors orthgonal to each other and to `vec1` using the formula
 * from "Building an Orthonormal Basis, Revisited" from Duff et al.
 */
static void generate_orthonormal_vectors(const vector3f_s *vec1,
                                         vector3f_s *vec2,
                                         vector3f_s *vec3) {
    float vx, vy, vz;
    vx = vec1->x;
    vy = vec1->y;
    vz = vec1->z;

    // Ensure vec1->z >= 0 to avoid numerical instability
    if (vz < 0.0f) {
        vx = -vx;
        vy = -vy;
        vz = -vz;
    }

    vec2->x = 1.0f - vx * vx / (1.0f + vz);
    vec2->y = -vx * vy / (1.0f + vz);
    vec2->z = -vx;

    vec3->x = -vx * vy / (1.0f + vz);
    vec3->y = 1.0f - vy * vy / (1.0f + vz);
    vec3->z = -vy;
}

void perturb_unit_vector(vector3f_s *vec, float std, ran1_state_s *rng_state) {
    if (std <= 0.0f) return;

    vector3f_s u_perturbation;
    vector3f_s v_perturbation;
    generate_orthonormal_vectors(vec, &u_perturbation, &v_perturbation);

    float u_factor;
    float v_factor;
    sample_from_standard_normal(&u_factor, &v_factor, rng_state);
    u_factor *= std;
    v_factor *= std;

    scale_vector3f(u_factor, &u_perturbation);
    scale_vector3f(v_factor, &v_perturbation);

    add_vector3f(vec, &u_perturbation, vec);
    add_vector3f(vec, &v_perturbation, vec);

    normalize_vector3f(vec);
}

void get_reflected_direction(const vector3f_s *incident_dir,
                             const vector3f_s *normal,
                             vector3f_s *reflected_dir) {
    // https://sunshine2k.de/articles/coding/vectorreflection/vectorreflection.html
    float incident_dot_normal = dot_vector3f(incident_dir, normal);
    vector3f_s scaled_normal = *normal;
    scale_vector3f(2.0f * incident_dot_normal, &scaled_normal);
    subtract_vector3f(incident_dir, &scaled_normal, reflected_dir);
}

bool get_refracted_direction(const vector3f_s *incident_dir,
                             const vector3f_s *normal,
                             float incident_ior,
                             float outgoing_ior,
                             vector3f_s *refracted_dir) {
    float incident_dot_normal = dot_vector3f(incident_dir, normal);

    // Make sure the normal points away from the incident direction
    vector3f_s corrected_normal = *normal;
    if (incident_dot_normal > 0.0f) {
        scale_vector3f(-1.0f, &corrected_normal);
        incident_dot_normal = -incident_dot_normal;
    }

    float r = incident_ior / outgoing_ior;
    float c = -incident_dot_normal;

    float radicand = 1.0f - r * r * (1.0f - c * c);
    if (radicand < 0.0f) {
        // Total internal reflection
        return true;
    }

    vector3f_s term1 = *incident_dir;
    scale_vector3f(r, &term1);

    vector3f_s term2 = corrected_normal;
    scale_vector3f(r * c - sqrtf(radicand), &term2);

    add_vector3f(&term1, &term2, refracted_dir);
    return false;
}

void rotate_x(vector3f_s *p, float theta) {
    vector3f_s p_old = *p;

    p->y = cosf(theta) * p_old.y - sinf(theta) * p_old.z;
    p->z = sinf(theta) * p_old.y + cosf(theta) * p_old.z;
}

void rotate_y(vector3f_s *p, float theta) {
    vector3f_s p_old = *p;

    p->x = cosf(theta) * p_old.x + sinf(theta) * p_old.z;
    p->z = -sinf(theta) * p_old.x + cosf(theta) * p_old.z;
}

void rotate_z(vector3f_s *p, float theta) {
    vector3f_s p_old = *p;

    p->x = cosf(theta) * p_old.x - sinf(theta) * p_old.y;
    p->y = sinf(theta) * p_old.x + cosf(theta) * p_old.y;
}

#endif
