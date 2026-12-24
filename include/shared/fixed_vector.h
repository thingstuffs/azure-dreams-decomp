#ifndef SHARED_FIXED_VECTOR_H
#define SHARED_FIXED_VECTOR_H

#include "shared/entity.h"

/* A point in signed 16.16 world coordinates, without a velocity: the target of the shop item motion, the
 * origin of a mesh effect and the point of a surface query. */
typedef struct FixedVector3 {
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
} FixedVector3;

#endif
