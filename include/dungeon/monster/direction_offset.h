#ifndef DUNGEON_MONSTER_DIRECTION_OFFSET_H
#define DUNGEON_MONSTER_DIRECTION_OFFSET_H

#include "common.h"

/* One facing's offset pair: signed x, unsigned y.  Monster tables hold eight, selected by facing. */
typedef struct { s16 x; u16 y; } Resource10DirectionOffset;

#endif
