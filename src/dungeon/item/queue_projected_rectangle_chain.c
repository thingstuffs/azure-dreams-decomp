#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "dungeon/item.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "dungeon/item/projected_rectangle.h"

/* Build scratch parameters and apply them to each object in a linked chain. */
s32 queue_projected_rectangle_chain(ProjectedRectangleBody *object, ObjectPosition *position,
                                    SpriteFrameState *sprite)
{
    SpriteQuadScratch *scratch;
    ObjectNodeHeader *next_node;
    s32 transform_result;

    scratch = SPRITE_SCRATCH;

    do {
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;

        transform_result = RotTransPers(
            &scratch->position,
            (s32 *)&scratch->screen_origin,
            &scratch->depth_cue,
            &scratch->gte_flag);
        scratch->sort_depth = transform_result - sprite->depth_bias;

        scratch->screen_origin.x -= object->copy.width >> 1;
        scratch->screen_origin.x +=
            (rsin((object->phase << 8) + (object->displacement << 7)) * (object->displacement >> 2)) >> 9;

        queue_visible_rectangle_copy(&object->copy, scratch);

        next_node = NODE_HEADER(object)->chain_next;
        if (next_node == 0) {
            break;
        }
        object = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    } while (1);
    return 0;
}
