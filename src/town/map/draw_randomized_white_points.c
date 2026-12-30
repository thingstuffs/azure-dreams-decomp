#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libgpu.h"
#include "sdk/libc.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "town/map.h"

/* Draws randomized white points around each object in the linked chain. */
s32 draw_randomized_white_points(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    s16 angle;
    s32 radius_offset;
    TILE_1 *packet;
    s32 point_index;
    WhitePointScratch *scratch;
    GpuContext *arena;
    ObjectNodeHeader *next_node;
    s32 random_value;
    s32 x_scale;
    GameWork *render_state;

    render_state = &g_game_work;
    scratch = WHITE_POINT_SCRATCH;
    scratch->ordering_table = &render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];

    while (1) {
        point_index = 0;
        do {
            s32 base_radius;

            arena = render_state->draw_buffer;
            packet = arena->packetCursor;
            arena->packetCursor = packet + 1;
            setlen(packet, GPU_TILE_1_LENGTH);
            packet->code = GPU_TILE_1;
            packet->r0 = COLOR_CHANNEL_MAX;
            packet->g0 = COLOR_CHANNEL_MAX;
            packet->b0 = COLOR_CHANNEL_MAX;

            random_value = rand();
            angle = random_value % 0x1000;

            x_scale = rsin(angle) >> 4;
            base_radius = object->work_97;
            radius_offset = (point_index / 8) % 12 + 72;
            scratch->position.vx =
                position->x.w.i + ((x_scale * (base_radius + radius_offset)) >> 8);

            scratch->position.vy =
                position->y.w.i +
                (((rcos(angle) >> 4) *
                  (object->work_97 + radius_offset)) >> 8);

            scratch->position.vz =
                position->z.w.i -
                (((rsin((point_index % 16) << 6) >> 4) *
                  (object->work_66 + 0x10)) >> 8);

            scratch->ot_index = RotTransPers(
                &scratch->position, (s32 *)scratch, &scratch->depth_cue, &scratch->gte_flag);
            packet->x0 = scratch->screen.x;
            packet->y0 = scratch->screen.y;

            if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {
                addPrim(&scratch->ordering_table[scratch->ot_index], packet);
            }
        } while (++point_index < 0x180);

        next_node = NODE_HEADER(object)->chain_next;
        if (next_node == NULL) {
            break;
        }
        object = NODE_BODY(next_node);
        position = next_node->position;
    }
    return 0;
}
