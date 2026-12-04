.intel_syntax noprefix

#include "asm_offsets.h"
#include "vector.h"

#if USE_ASM_IMPLEMENTATION

.section .text

.global scale_vector3f_no_simd
scale_vector3f_no_simd:
        // Note: mulss requires the destination to be an
        // xmm register. It can't be a memory address.

        // Scale the x-component
        movss xmm1, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm1, xmm0
        movss DWORD PTR [rdi + VECTOR3F_X_OFFSET], xmm1

        // Scale the y-component
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm1, xmm0
        movss DWORD PTR [rdi + VECTOR3F_Y_OFFSET], xmm1

        // Scale the z-component
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm1, xmm0
        movss DWORD PTR [rdi + VECTOR3F_Z_OFFSET], xmm1

        ret

/*
 * Broadcasts the first lane of the
 * given xmm register to all lanes.
 */
.macro broadcast_xmm xmm
        shufps \xmm, \xmm, 0b00000000
.endm

/*
 * Sets the first three lanes of the given
 * xmm register from the given vector.
 */
.macro vector3f_to_xmm xmm, vec
        // pxor \xmm, \xmm
        insertps \xmm, DWORD PTR [\vec + VECTOR3F_X_OFFSET], 0b00000000
        insertps \xmm, DWORD PTR [\vec + VECTOR3F_Y_OFFSET], 0b00010000
        insertps \xmm, DWORD PTR [\vec + VECTOR3F_Z_OFFSET], 0b00100000
.endm

/*
 * Sets the given vector's elements from the
 * first three lanes of the given xmm register.
 */
.macro xmm_to_vector3f vec, xmm
        pextrd DWORD PTR [\vec + VECTOR3F_X_OFFSET], \xmm, 0
        pextrd DWORD PTR [\vec + VECTOR3F_Y_OFFSET], \xmm, 1
        pextrd DWORD PTR [\vec + VECTOR3F_Z_OFFSET], \xmm, 2
.endm

/*
 * Writes the dot product of the first three
 * lanes of the given xmm registers to the
 * first lane of the destination xmm register.
 */
.macro dot_xmm xmmi, xmmj
        dpps \xmmi, \xmmj, 0b01110001
.endm

.global scale_vector3f
scale_vector3f:
        // Broadcast factor
        broadcast_xmm xmm0

        // Save vec into xmm1
        vector3f_to_xmm xmm1, rdi

        // Scale vec by factor
        mulps xmm1, xmm0

        // Save vec
        xmm_to_vector3f rdi, xmm1

        ret

.global dot_vector3f_no_simd
dot_vector3f_no_simd:
        // Zero out the return value
        pxor xmm0, xmm0

        // Accumulate vec1->x * vec2->x
        movss xmm1, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm1, DWORD PTR [rsi + VECTOR3F_X_OFFSET]
        addss xmm0, xmm1

        // Accumulate vec1->y * vec2->y
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm1, DWORD PTR [rsi + VECTOR3F_Y_OFFSET]
        addss xmm0, xmm1

        // Accumulate vec1->z * vec2->z
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm1, DWORD PTR [rsi + VECTOR3F_Z_OFFSET]
        addss xmm0, xmm1

        ret

.global dot_vector3f
dot_vector3f:
        // Save the vectors into xmm0 and xmm1
        vector3f_to_xmm xmm0, rdi
        vector3f_to_xmm xmm1, rsi

        // Perform the dot product
        dot_xmm xmm0, xmm1

        ret

.global len_vector3f_no_simd
len_vector3f_no_simd:
        // Zero out the return value
        pxor xmm0, xmm0

        // Copy the vector pointer argument into the second integer argument
        mov rsi, rdi

        // Get the squared norm of the vector
        call dot_vector3f

        // Square root the result
        sqrtss xmm0, xmm0

        ret

.global len_vector3f
len_vector3f:
        vector3f_to_xmm xmm0, rdi
        dot_xmm xmm0, xmm0
        sqrtss xmm0, xmm0
        ret

.global normalize_vector3f_no_simd
normalize_vector3f_no_simd:
        // Copy the vector pointer argument into the second integer argument
        mov rsi, rdi

        // Get the squared norm of the vector
        call dot_vector3f

        // Get the reciprocal of the square root of the squared norm
        rsqrtss xmm0, xmm0

        // Normalize the x-component
        movss xmm1, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm1, xmm0
        movss DWORD PTR [rdi + VECTOR3F_X_OFFSET], xmm1

        // Normalize the y-component
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm1, xmm0
        movss DWORD PTR [rdi + VECTOR3F_Y_OFFSET], xmm1

        // Normalize the z-component
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm1, xmm0
        movss DWORD PTR [rdi + VECTOR3F_Z_OFFSET], xmm1

        ret

.global normalize_vector3f
normalize_vector3f:
        // Save vec into xmm0 and xmm1
        vector3f_to_xmm xmm0, rdi
        movaps xmm1, xmm0

        // Write the reciprocal of the length of vec to all lanes of xmm1
        dot_xmm xmm1, xmm1
        rsqrtss xmm1, xmm1  // reciprocal square root
        broadcast_xmm xmm1

        // Divide each component of vec by the length of vec
        mulps xmm0, xmm1

        // Save vec
        xmm_to_vector3f rdi, xmm0

        ret

.global add_vector3f_no_simd
add_vector3f_no_simd:
        // Add the x-components
        movss xmm0, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        addss xmm0, DWORD PTR [rsi + VECTOR3F_X_OFFSET]
        movss DWORD PTR [rdx + VECTOR3F_X_OFFSET], xmm0

        // Add the y-components
        movss xmm0, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        addss xmm0, DWORD PTR [rsi + VECTOR3F_Y_OFFSET]
        movss DWORD PTR [rdx + VECTOR3F_Y_OFFSET], xmm0

        // Add the z-components
        movss xmm0, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        addss xmm0, DWORD PTR [rsi + VECTOR3F_Z_OFFSET]
        movss DWORD PTR [rdx + VECTOR3F_Z_OFFSET], xmm0

        ret

.global add_vector3f
add_vector3f:
        vector3f_to_xmm xmm0, rdi
        vector3f_to_xmm xmm1, rsi
        addps xmm0, xmm1
        xmm_to_vector3f rdx, xmm0
        ret

.global subtract_vector3f_no_simd
subtract_vector3f_no_simd:
        // Subtract the x-components
        movss xmm0, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        subss xmm0, DWORD PTR [rsi + VECTOR3F_X_OFFSET]
        movss DWORD PTR [rdx + VECTOR3F_X_OFFSET], xmm0

        // Subtract the y-components
        movss xmm0, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        subss xmm0, DWORD PTR [rsi + VECTOR3F_Y_OFFSET]
        movss DWORD PTR [rdx + VECTOR3F_Y_OFFSET], xmm0

        // Subtract the z-components
        movss xmm0, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        subss xmm0, DWORD PTR [rsi + VECTOR3F_Z_OFFSET]
        movss DWORD PTR [rdx + VECTOR3F_Z_OFFSET], xmm0

        ret

.global subtract_vector3f
subtract_vector3f:
        vector3f_to_xmm xmm0, rdi
        vector3f_to_xmm xmm1, rsi
        subps xmm0, xmm1
        xmm_to_vector3f rdx, xmm0
        ret

.global cross_vector3f
cross_vector3f:
        // Calculate the x-component
        movss xmm0, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm0, DWORD PTR [rsi + VECTOR3F_Z_OFFSET]
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm1, DWORD PTR [rsi + VECTOR3F_Y_OFFSET]
        subss xmm0, xmm1
        movss DWORD PTR [rdx + VECTOR3F_X_OFFSET], xmm0

        // Calculate the y-component
        movss xmm0, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm0, DWORD PTR [rsi + VECTOR3F_X_OFFSET]
        movss xmm1, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm1, DWORD PTR [rsi + VECTOR3F_Z_OFFSET]
        subss xmm0, xmm1
        movss DWORD PTR [rdx + VECTOR3F_Y_OFFSET], xmm0

        // Calculate the z-component
        movss xmm0, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm0, DWORD PTR [rsi + VECTOR3F_Y_OFFSET]
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm1, DWORD PTR [rsi + VECTOR3F_X_OFFSET]
        subss xmm0, xmm1
        movss DWORD PTR [rdx + VECTOR3F_Z_OFFSET], xmm0

        ret

generate_orthonormal_vectors:
        // Store vec1's components in xmm0, xmm1, and xmm2
        movss xmm0, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        movss xmm1, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        movss xmm2, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]

        // Store two commonly used constants
        movss xmm3, DWORD PTR [rip + f32_sign_mask]
        movss xmm4, DWORD PTR [rip + f32_one]

        // Ensure vec1->z >= 0 to avoid numerical instability
        pxor xmm5, xmm5
        ucomiss xmm2, xmm5  // compare vec1->z to 0
        jae set_outputs     // jump if above or equal

        // Negate vec1
        xorps xmm0, xmm3
        xorps xmm1, xmm3
        xorps xmm2, xmm3

set_outputs:
        // vec2->x = 1.0 - vec1->x * vec1->x / (1.0 + vec1->z)
        movss xmm5, xmm4  // xmm5 = 1.0
        movss xmm6, xmm0  // xmm6 = vec1->x
        mulss xmm6, xmm6  // xmm6 = vec1->x * vec1->x
        movss xmm7, xmm4  // xmm7 = 1.0
        addss xmm7, xmm2  // xmm7 = 1.0 + vec1->z
        divss xmm6, xmm7  // xmm6 = vec1->x * vec1->x / (1.0 + vec1->z)
        subss xmm5, xmm6  // xmm5 = 1.0 - vec1->x * vec1->x / (1.0 + vec1->z)
        movss DWORD PTR [rsi + VECTOR3F_X_OFFSET], xmm5

        // vec2->y = -vec1->x * vec1->y / (1.0 + vec1->z)
        movss xmm5, xmm0  // xmm5 = vec1->x
        mulss xmm5, xmm1  // xmm5 = vec1->x * vec1->y
        xorps xmm5, xmm3  // xmm5 = -vec1->x * vec1->y
        movss xmm6, xmm4  // xmm6 = 1.0
        addss xmm6, xmm2  // xmm6 = 1.0 + vec1->z
        divss xmm5, xmm6  // xmm5 = -vec1->x * vec1->y / (1.0 + vec1->z)
        movss DWORD PTR [rsi + VECTOR3F_Y_OFFSET], xmm5

        // vec2->z = -vec1->x
        movss xmm5, xmm0  // xmm5 = vec1->x
        xorps xmm5, xmm3  // xmm5 = -vec1->x
        movss DWORD PTR [rsi + VECTOR3F_Z_OFFSET], xmm5

        // vec3->x = -vec1->x * vec1->y / (1.0 + vec1->z)
        movss xmm5, xmm0  // xmm5 = vec1->x
        mulss xmm5, xmm1  // xmm5 = vec1->x * vec1->y
        xorps xmm5, xmm3  // xmm5 = -vec1->x * vec1->y
        movss xmm6, xmm4  // xmm6 = 1.0
        addss xmm6, xmm2  // xmm6 = 1.0 + vec1->z
        divss xmm5, xmm6  // xmm5 = -vec1->x * vec1->y / (1.0 + vec1->z)
        movss DWORD PTR [rdx + VECTOR3F_X_OFFSET], xmm5

        // vec3->y = 1.0 - vec1->y * vec1->y / (1.0 + vec1->z)
        movss xmm5, xmm4  // xmm5 = 1.0
        movss xmm6, xmm1  // xmm6 = vec1->y
        mulss xmm6, xmm6  // xmm6 = vec1->y * vec1->y
        movss xmm7, xmm4  // xmm7 = 1.0
        addss xmm7, xmm2  // xmm7 = 1.0 + vec1->z
        divss xmm6, xmm7  // xmm6 = vec1->y * vec1->y / (1.0 + vec1->z)
        subss xmm5, xmm6  // xmm5 = 1.0 - vec1->y * vec1->y / (1.0 + vec1->z)
        movss DWORD PTR [rdx + VECTOR3F_Y_OFFSET], xmm5

        // vec3->z = -vy
        movss xmm5, xmm1  // xmm5 = vec1->y
        xorps xmm5, xmm3  // xmm5 = -vec1->y
        movss DWORD PTR [rdx + VECTOR3F_Z_OFFSET], xmm5

        ret

.global perturb_unit_vector
perturb_unit_vector:
        pxor xmm1, xmm1
        ucomiss xmm0, xmm1  // compare std to 0
        jbe quit            // jump if below or equal

        // Save the vec and rng_state pointers into r12 and r13, which are callee-
        // saved registers. We do this so that we can safely clobber rdi and rsi later.
        push r12
        mov r12, rdi
        push r13
        mov r13, rsi

        // Set up the stack frame
        push rbp
        mov rbp, rsp

        // Allocate stack space for std, the two perturbation
        // directions, and the two corresponding coefficients
        sub rsp, 4
        sub rsp, VECTOR3F_SIZE
        sub rsp, VECTOR3F_SIZE
        sub rsp, 8

        // Keep rsp aligned to 16 bytes, as required by the
        // ABI, by zeroing out its four least significant bits
        mov rax, 0b1111  // 15
        not rax
        and rsp, rax

        // Define helper constants for accessing the stack
        // variables with respect to the base pointer
        .equ STD_OFFSET, 4
        .equ VEC1_OFFSET, (STD_OFFSET + VECTOR3F_SIZE)
        .equ VEC2_OFFSET, (VEC1_OFFSET + VECTOR3F_SIZE)
        .equ COEF1_OFFSET, (VEC2_OFFSET + 4)
        .equ COEF2_OFFSET, (COEF1_OFFSET + 4)

        // Save std to the stack
        movss DWORD PTR [rbp - STD_OFFSET], xmm0

        // Set the two perturbation directions to be orthonormal to vec
        lea rsi, [rbp - VEC1_OFFSET]
        lea rdx, [rbp - VEC2_OFFSET]
        call generate_orthonormal_vectors

        // Sample two coefficients for the two perturbation directions
        lea rdi, [rbp - COEF1_OFFSET]
        lea rsi, [rbp - COEF2_OFFSET]
        mov rdx, r13
        call sample_from_standard_normal

        // Scale the coefficients by std
        movss xmm0, DWORD PTR [rbp - STD_OFFSET]
        movss xmm1, DWORD PTR [rbp - COEF1_OFFSET]
        movss xmm2, DWORD PTR [rbp - COEF2_OFFSET]
        mulss xmm1, xmm0
        mulss xmm2, xmm0
        movss DWORD PTR [rbp - COEF1_OFFSET], xmm1
        movss DWORD PTR [rbp - COEF2_OFFSET], xmm2

        // Scale the first direction by the first coefficient
        movss xmm0, DWORD PTR [rbp - COEF1_OFFSET]
        lea rdi, [rbp - VEC1_OFFSET]
        call scale_vector3f

        // Scale the second direction by the second coefficient
        movss xmm0, DWORD PTR [rbp - COEF2_OFFSET]
        lea rdi, [rbp - VEC2_OFFSET]
        call scale_vector3f

        // Add the first vector to the output vector
        lea rdi, [rbp - VEC1_OFFSET]
        mov rsi, r12
        mov rdx, r12
        call add_vector3f

        // Add the second vector to the output vector
        lea rdi, [rbp - VEC2_OFFSET]
        mov rsi, r12
        mov rdx, r12
        call add_vector3f

        // Normalize the output vector
        mov rdi, r12
        call normalize_vector3f

        // Restore the caller's stack frame
        mov rsp, rbp
        pop rbp

        // Restore callee-saved registers
        pop r13
        pop r12
quit:
        ret

.global get_reflected_direction_no_simd
get_reflected_direction_no_simd:
        // Calculate the dot product of incident_dir with normal
        call dot_vector3f

        // Multiply the dot product by 2
        addss xmm0, xmm0

        // Store the incident direction in the xmm registers
        movss xmm1, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        movss xmm2, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        movss xmm3, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]

        // Store the normal in the xmm registers
        movss xmm4, DWORD PTR [rsi + VECTOR3F_X_OFFSET]
        movss xmm5, DWORD PTR [rsi + VECTOR3F_Y_OFFSET]
        movss xmm6, DWORD PTR [rsi + VECTOR3F_Z_OFFSET]

        // Scale the normal
        mulss xmm4, xmm0
        mulss xmm5, xmm0
        mulss xmm6, xmm0

        // Subtract the scaled normal from the incident direction
        subss xmm1, xmm4
        subss xmm2, xmm5
        subss xmm3, xmm6

        // Save the output
        movss DWORD PTR [rdx + VECTOR3F_X_OFFSET], xmm1
        movss DWORD PTR [rdx + VECTOR3F_Y_OFFSET], xmm2
        movss DWORD PTR [rdx + VECTOR3F_Z_OFFSET], xmm3

        ret

.global get_reflected_direction
get_reflected_direction:
        // Calculate the dot product of incident_dir with normal
        call dot_vector3f

        // Multiply the dot product by 2
        addss xmm0, xmm0

        // Broadcast the first element in xmm0 to all four elements
        // so that we can use it later in a packed instruction
        shufps xmm0, xmm0, 0b00000000

        // Store the incident direction in xmm1
        insertps xmm1, DWORD PTR [rdi + VECTOR3F_X_OFFSET], 0b00000000
        insertps xmm1, DWORD PTR [rdi + VECTOR3F_Y_OFFSET], 0b00010000
        insertps xmm1, DWORD PTR [rdi + VECTOR3F_Z_OFFSET], 0b00100000

        // Store the normal in xmm2
        insertps xmm2, DWORD PTR [rsi + VECTOR3F_X_OFFSET], 0b00000000
        insertps xmm2, DWORD PTR [rsi + VECTOR3F_Y_OFFSET], 0b00010000
        insertps xmm2, DWORD PTR [rsi + VECTOR3F_Z_OFFSET], 0b00100000

        // Scale the normal
        mulps xmm2, xmm0

        // Subtract the scaled normal from the incident direction
        subps xmm1, xmm2

        // Save the output
        pextrd DWORD PTR [rdx + VECTOR3F_X_OFFSET], xmm1, 0
        pextrd DWORD PTR [rdx + VECTOR3F_Y_OFFSET], xmm1, 1
        pextrd DWORD PTR [rdx + VECTOR3F_Z_OFFSET], xmm1, 2

        ret

.global get_refracted_direction
get_refracted_direction:
        // Calculate r = incident_ior / outgoing_ior first
        // so that we can then clobber xmm0 and xmm1 below
        divss xmm0, xmm1
        movss xmm4, xmm0

        // Calculate the dot product of incident_dir with normal
        call dot_vector3f

        // Store the incident direction in xmm1
        insertps xmm1, DWORD PTR [rdi + VECTOR3F_X_OFFSET], 0b00000000
        insertps xmm1, DWORD PTR [rdi + VECTOR3F_Y_OFFSET], 0b00010000
        insertps xmm1, DWORD PTR [rdi + VECTOR3F_Z_OFFSET], 0b00100000

        // Store the normal in xmm2
        insertps xmm2, DWORD PTR [rsi + VECTOR3F_X_OFFSET], 0b00000000
        insertps xmm2, DWORD PTR [rsi + VECTOR3F_Y_OFFSET], 0b00010000
        insertps xmm2, DWORD PTR [rsi + VECTOR3F_Z_OFFSET], 0b00100000

        // Set up a sign mask
        movss xmm3, DWORD PTR [rip + f32_sign_mask]
        shufps xmm3, xmm3, 0b00000000  // broadcast the first element to all four elements

        // Flip the normal if it points away from the incident direction
        pxor xmm5, xmm5
        ucomiss xmm0, xmm5  // compare the dot product to 0
        jbe calculate       // jump if below or equal
        xorps xmm0, xmm3
        xorps xmm2, xmm3

calculate:
        // Calculate c = -incident_dot_normal
        xorps xmm0, xmm3

        // Calculate radicand = 1.0 - r * r * (1.0 - c * c)
        movss xmm5, xmm0  // radicand = c
        mulss xmm5, xmm5  // radicand = c * c
        subss xmm5, DWORD PTR [rip + f32_one]  // radicand = c * c - 1.0
        xorps xmm5, xmm3  // radicand = 1.0 - c * c
        mulss xmm5, xmm4  // radicand = r * (1.0 - c * c)
        mulss xmm5, xmm4  // radicand = r * r * (1.0 - c * c)
        xorps xmm5, xmm3  // radicand = -r * r * (1.0 - c * c)
        addss xmm5, DWORD PTR [rip + f32_one]  // radicand = 1.0 - r * r * (1.0 - c * c)

        pxor xmm6, xmm6
        ucomiss xmm5, xmm6  // compare the radicand to 0
        jae radicand_valid  // jump if above or equal
        mov eax, 1
        ret

radicand_valid:
        // Calculate term 1: scale the incident direction by r
        shufps xmm4, xmm4, 0b00000000  // broadcast the first element to all four elements
        mulps xmm1, xmm4

        // Calculate term 2: scale the normal by (r * c - sqrt(radicand))
        mulss xmm0, xmm4
        sqrtss xmm5, xmm5
        subss xmm0, xmm5
        shufps xmm0, xmm0, 0b00000000  // broadcast the first element to all four elements 
        mulps xmm2, xmm0

        // Sum the two vector terms
        addps xmm1, xmm2

        // Save the output
        pextrd DWORD PTR [rdx + VECTOR3F_X_OFFSET], xmm1, 0
        pextrd DWORD PTR [rdx + VECTOR3F_Y_OFFSET], xmm1, 1
        pextrd DWORD PTR [rdx + VECTOR3F_Z_OFFSET], xmm1, 2

        mov eax, 0
        ret

/*
 * Preamble used by the rotate_* functions below
 * to set xmm0 = cos(theta) and xmm1 = sin(theta).
 */
.macro rotation_preamble
        // Save rdi in case it gets clobbered by cosf or sinf below
        push rdi

        // Set up the stack frame
        push rbp
        mov rbp, rsp

        // Allocate enough stack space for two floats,
        // rounded up to keep 16 byte alignment
        sub rsp, 16

        // Save theta to the stack
        movss DWORD PTR [rbp - 4], xmm0

        // Save sin(theta) to the stack
        call sinf
        movss DWORD PTR [rbp - 8], xmm0

        // Set xmm0 = cos(theta)
        movss xmm0, DWORD PTR [rbp - 4]
        call cosf

        // Set xmm1 = sin(theta)
        movss xmm1, DWORD PTR [rbp - 8]

        // Restore the caller's stack frame
        mov rsp, rbp
        pop rbp

        pop rdi
.endm

.global rotate_x
rotate_x:
        // Set xmm0 = cos(theta) and xmm1 = sin(theta)
        rotation_preamble

        // Calculate the new y-component
        movss xmm2, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm2, xmm0
        movss xmm3, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm3, xmm1
        subss xmm2, xmm3

        // Calculate the new z-component
        movss xmm3, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm3, xmm1
        movss xmm4, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm4, xmm0
        addss xmm3, xmm4

        // Save the output
        movss DWORD PTR [rdi + VECTOR3F_Y_OFFSET], xmm2
        movss DWORD PTR [rdi + VECTOR3F_Z_OFFSET], xmm3

        ret

.global rotate_y
rotate_y:
        // Set xmm0 = cos(theta) and xmm1 = sin(theta)
        rotation_preamble

        // Calculate the new x-component
        movss xmm2, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm2, xmm0
        movss xmm3, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm3, xmm1
        addss xmm2, xmm3

        // Calculate the new z-component
        movss xmm3, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm3, xmm1
        movss xmm4, DWORD PTR [rdi + VECTOR3F_Z_OFFSET]
        mulss xmm4, xmm0
        subss xmm4, xmm3

        // Save the output
        movss DWORD PTR [rdi + VECTOR3F_X_OFFSET], xmm2
        movss DWORD PTR [rdi + VECTOR3F_Z_OFFSET], xmm4

        ret

.global rotate_z
rotate_z:
        // Set xmm0 = cos(theta) and xmm1 = sin(theta)
        rotation_preamble

        // Calculate the new x-component
        movss xmm2, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm2, xmm0
        movss xmm3, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm3, xmm1
        subss xmm2, xmm3

        // Calculate the new y-component
        movss xmm3, DWORD PTR [rdi + VECTOR3F_X_OFFSET]
        mulss xmm3, xmm1
        movss xmm4, DWORD PTR [rdi + VECTOR3F_Y_OFFSET]
        mulss xmm4, xmm0
        addss xmm4, xmm3

        // Save the output
        movss DWORD PTR [rdi + VECTOR3F_X_OFFSET], xmm2
        movss DWORD PTR [rdi + VECTOR3F_Y_OFFSET], xmm4

        ret

.section .rodata

f32_sign_mask:
        // The most significant bit is one, corresponding to
        // the sign bit for IEEE 754 single-precision floats
        .long 0x80000000

f32_one:
        // Directly injects the f32 representation of 1.0
        .float 1.0

#endif
