#include <stddef.h>  // for offsetof

#include "vector.h"

/**
 * Macro for emitting an `.ascii` assembler directive containing `sym` and
 * `val` into the compiled assembly. This is intended to be used to extract 
 * the byte offsets of members in C structs. The resulting assembly is then
 * scraped by the build script to create a header file with a `#define` for
 * each offset that can be conveniently used in hand-written assembly files.
 * The intermediate assembly that this file compiles to is not linked into
 * the main codebase. The macro definition is vibe coded.
 */
#define DEFINE(sym, val) \
    __asm__ volatile("\n.ascii \"->" #sym " %c0\"" : : "i" (val))

void generate_offsets(void) {
    DEFINE(VECTOR2F_X_OFFSET, offsetof(vector2f_s, x));
    DEFINE(VECTOR2F_Y_OFFSET, offsetof(vector2f_s, y));
    DEFINE(VECTOR2F_SIZE, sizeof(vector2f_s));

    DEFINE(VECTOR3F_X_OFFSET, offsetof(vector3f_s, x));
    DEFINE(VECTOR3F_Y_OFFSET, offsetof(vector3f_s, y));
    DEFINE(VECTOR3F_Z_OFFSET, offsetof(vector3f_s, z));
    DEFINE(VECTOR3F_SIZE, sizeof(vector3f_s));
}
