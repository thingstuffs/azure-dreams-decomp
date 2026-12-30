#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "dungeon/item.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "dungeon/item/projected_rectangle.h"

/* Project each node, center its rectangle horizontally and add a sideways sine offset. Queue visible copies at the
 * adjusted depth. */
s32 queue_projected_rectangle_chain(ProjectedRectangleBody *body, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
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
            &scratch->screen_origin.word,
            &scratch->depth_cue,
            &scratch->gte_flag);
        scratch->sort_depth = transform_result - sprite->depth_bias;

        scratch->screen_origin.point.x -= body->copy.width >> 1;
        scratch->screen_origin.point.x +=
            (rsin((body->phase << 8) + (body->displacement << 7)) * (body->displacement >> 2)) >> 9;

        queue_visible_rectangle_copy(&body->copy, scratch);

        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == NULL) {
            break;
        }
        body = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    } while (1);
    return 0;
}
