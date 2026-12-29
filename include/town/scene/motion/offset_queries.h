#ifndef TOWN_SCENE_MOTION_OFFSET_QUERIES_H
#define TOWN_SCENE_MOTION_OFFSET_QUERIES_H

#include "town/scene/motion.h"
#include "shared/vector.h"
s16 func_8025E01C(ObjectPosition *position);
short query_position_with_first_component_offset(ObjectPosition *position);
short query_position_with_second_component_offset(ObjectPosition *position);

/* Query callers fill the leading coordinates and reserve space for the query scratch words. */
typedef struct TownPositionQueryScratch {
    IntVector3 position;
    s32 unused[3];
} TownPositionQueryScratch;

#endif
