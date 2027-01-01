#ifndef TOWN_SCENE_MOTION_OFFSET_QUERIES_H
#define TOWN_SCENE_MOTION_OFFSET_QUERIES_H

#include "town/scene/motion.h"
#include "shared/vector.h"
s16 old_minigame_query_ground_height(ObjectPosition *position); /* 0x8025E01C */
short max_sampled_position_minus_x_offset(ObjectPosition *position);
short max_sampled_position_minus_y_offset(ObjectPosition *position);

/* Query callers fill the leading coordinates and reserve space for the query scratch words. */
typedef struct TownPositionQueryScratch {
    IntVector3 position;
    s32 unused[3];
} TownPositionQueryScratch;

#endif
