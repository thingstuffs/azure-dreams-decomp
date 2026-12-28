#include "engine/graphics/sprite_list.h"
#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "slus.h"

/* Draw each sprite of a linked chain that is not hidden at its x and y, with z plus depth_bias as its depth. */
s32 draw_linked_sprites(void *first_payload, ObjectPosition *first_coords, SpriteFrameState *sprite) {
    void *payload;
    ObjectPosition *coords;
    SpriteFrameState *record;
    ObjectNodeHeader *next_node;
    SpriteQuadScratch *scratch;

    payload = first_payload;
    coords = first_coords;
    record = sprite;
    scratch = SPRITE_SCRATCH;

    while (1) {
        if (!(record->flags & SPRITE_HIDDEN)) {
            scratch->position.vx = coords->x.w.i;
            scratch->position.vy = coords->y.w.i;
            draw_sprite_parts(payload, record, (s16)(coords->z.w.i + record->depth_bias));
        }

        next_node = NODE_HEADER(payload)->chain_next;
        payload = NODE_BODY(next_node);
        if (next_node == 0) {
            break;
        }
        coords = next_node->position;
        record = next_node->sprite;
    }

    return 0;
}

/* Return the query result as a signed halfword. */
short draw_linked_sprites_and_narrow_result(void *payload, struct ObjectPosition *coords, struct SpriteFrameState *sprite)
{
    return draw_linked_sprites(payload, coords, sprite);
}
