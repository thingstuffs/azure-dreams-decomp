#include "common.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "engine/entity.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node_flags.h"

/* Runs active draw callbacks, clearing orphaned slots and stopping when the frame packet arena overflows. */
void dispatch_registered_draw_callbacks(void) {
    s32 i;

    for (i = 0; i < DRAW_CALLBACK_COUNT; i++) {
        s32 (*callback)() = registered_draw_callbacks[i];
        if (callback != NULL) {
            ObjectNodeHeader *node = registered_draw_objects[i];
            if (node != NULL) {
                if (!(node->flags & NODE_SKIP_DRAW)) {
                    callback(node + 1, node->position, node->sprite);
                    if (is_frame_packet_arena_overflowed(g_game_work.draw_buffer->packetCursor)) {
                        break;
                    }
                }
            } else {
                registered_draw_callbacks[i] = NULL;
            }
        }
    }
}
