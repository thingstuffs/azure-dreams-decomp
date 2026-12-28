#ifndef SHARED_DUNGEON_MOVING_VIEWS_H
#define SHARED_DUNGEON_MOVING_VIEWS_H
#include "common.h"
/* Partial moving-effect views. */
typedef struct MovingParameter {
    u8 pad_00[0x8];
    u32 outer_color;
} MovingParameter;

typedef struct MovingHeight {
    u16 target_height;
} MovingHeight;



#endif
