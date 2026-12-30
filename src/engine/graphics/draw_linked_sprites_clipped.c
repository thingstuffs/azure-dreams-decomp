#include "engine/graphics/sprite_list.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "engine/entity.h"
#include "engine/graphics.h"

/* Draws the sprites of the chain that are not hidden, until the chain ends or the packet arena overflows. Returns 0. */
s32 draw_linked_sprites_clipped(void *first_body, struct ObjectPosition *position, SpriteFrameState *sprite) {
    void *body = first_body;
    ObjectNodeHeader *next_link;

    do {
        if (!(sprite->flags & SPRITE_HIDDEN)) {
            draw_sprite_clipped(body, position, sprite, sprite->depth_bias);
            if (is_frame_packet_arena_overflowed(g_game_work.draw_buffer->packetCursor)) {
                return 0;
            }
        }
        next_link = NODE_HEADER(body)->chain_next;
        if (next_link == NULL) {
            return 0;
        }
        body = NODE_BODY(next_link);
        position = next_link->position;
        sprite = next_link->sprite;
    } while (1);
}
