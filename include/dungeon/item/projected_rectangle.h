#ifndef DUNGEON_ITEM_PROJECTED_RECTANGLE_H
#define DUNGEON_ITEM_PROJECTED_RECTANGLE_H

#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"

/* The drawer offsets the projected copy horizontally before queuing it. */
typedef struct ProjectedRectangleBody {
    RectangleCopy copy;
    s32 displacement;
    s16 phase;
} ProjectedRectangleBody;

s32 queue_projected_rectangle_chain(ProjectedRectangleBody *object, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);

#endif
