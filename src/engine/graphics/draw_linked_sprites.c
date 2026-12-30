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
    SpriteFrameState *current_sprite;
    ObjectNodeHeader *next_node;
    SpriteQuadScratch *scratch;

    payload = first_payload;
    coords = first_coords;
    current_sprite = sprite;
    scratch = SPRITE_SCRATCH;

    while (1) {
        if (!(current_sprite->flags & SPRITE_HIDDEN)) {
            scratch->position.vx = coords->x.w.i;
            scratch->position.vy = coords->y.w.i;
            draw_sprite_parts(payload, current_sprite, (s16)(coords->z.w.i + current_sprite->depth_bias));
        }

        next_node = NODE_HEADER(payload)->chain_next;
        payload = NODE_BODY(next_node);
        if (next_node == NULL) {
            break;
        }
        coords = next_node->position;
        current_sprite = next_node->sprite;
    }

    return 0;
}

/* Draw the visible linked sprites with draw_linked_sprites and return its result, always 0. */
short draw_linked_sprites_and_narrow_result(void *payload, struct ObjectPosition *position,
                                            struct SpriteFrameState *sprite) {
    return draw_linked_sprites(payload, position, sprite);
}
