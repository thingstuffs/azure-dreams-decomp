#ifndef SHARED_VEC3S_H
#define SHARED_VEC3S_H
#include "common.h"

/* Three signed halfwords stored inline at a 6-byte stride (no pad word, so not an SVECTOR): the view-source
 * position copy_view_source_position reads, the vectors project_vector_by_view_angle maps, and caller offsets
 * and colours. */
typedef struct Vec3s {
    s16 x;
    s16 y;
    s16 z;
} Vec3s;

#endif
