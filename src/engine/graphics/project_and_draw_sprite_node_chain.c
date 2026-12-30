#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"

#include "engine/entity.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "engine/graphics/sprite_scratch.h"

/* Projects and draws each sprite of a linked chain that is not hidden; stops early if the frame packet arena
 * overflows. */
s32 project_and_draw_sprite_node_chain(void *first_data, ObjectPosition *first_coords, SpriteFrameState *sprite) {
    u8 *node_data = first_data;
    ObjectPosition *coords = first_coords;
    SpriteFrameState *current_sprite = sprite;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        if (!(current_sprite->flags & SPRITE_HIDDEN)) {
            scratch->vertices[0].vx = coords->x.w.i;
            scratch->vertices[0].vy = coords->y.w.i;
            scratch->vertices[0].vz = coords->z.w.i;
            RotTransPers(&scratch->vertices[0], (s32 *)&scratch->position, &scratch->depth_cue, &scratch->gte_flag);
            draw_sprite_parts(node_data, current_sprite, current_sprite->depth_bias);
            if (is_frame_packet_arena_overflowed(g_game_work.draw_buffer->packetCursor)) {
                return 0;
            }
        }

        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        node_data = NODE_BODY(next_node);
        coords = next_node->position;
        current_sprite = next_node->sprite;
    }
}
