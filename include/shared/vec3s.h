#ifndef SHARED_VEC3S_H
#define SHARED_VEC3S_H
#include "common.h"

/* Three signed halfwords stored inline at a 6-byte stride (no pad word, so not an SVECTOR): the view-source
 * position copy_view_source_position reads, the vectors project_vector_by_view_angle maps, and caller offsets
 * and colours.  Its own header, because several folder files keep a private Vec3s of other signedness (the
 * town shop's s8 text triple, the u16 view in dungeon_ovl_197e800.h, the u16-z view in
 * project_textured_quad_or_callback.c); those are separate objects. */
typedef struct Vec3s {
    s16 x;
    s16 y;
    s16 z;
} Vec3s;

#endif
