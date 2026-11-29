#include "dungeon/effect.h"
#include "dungeon/effect/motion.h"
#include "shared/dungeon_effect_views.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

typedef struct BallPointPacket {
    GpuLinkTag tag;
    union {
        u32 color;
        struct { u8 r, g, b, code; } channels;
    } rgb;
    s32 xy;
} BallPointPacket;

typedef struct BallPointScratch {
    SVECTOR position;
    u8 pad_08[0x10];
    void *packet_cursor;
    u8 pad_1C[4];
    GpuLinkTag *ordering_table;
    u8 pad_24[0x6C];
    s32 depth_cue;
    s32 gte_flag;
    u8 pad_98[0x28];
    u32 ot_index;
} BallPointScratch;

/* Mark the ball effect active and queue its brightness-scaled point tiles. */
s32 draw_ball_effect_points(PointRecord *first_point, ObjectPosition *first_position)
{
    particle_effect_active = 1;
    {
        PointRecord *point = first_point;
        ObjectPosition *position = first_position;
        GameWork *render_state = &g_game_work;
        GpuContext *render_ctx;
        void *packet_start;
        BallPointScratch *scratch = (BallPointScratch *)0x1F800000;
        BallPointPacket *tile;
        DR_MODE *draw_mode;
        GpuContext *final_render_ctx;
        s32 color_value;
        u16 draw_page;
        ObjectNodeHeader *next_node;
        void *next_data;

        render_ctx = g_game_work.draw_buffer;
        packet_start = render_ctx->packetCursor;
        scratch->ordering_table = (GpuLinkTag *)&render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
        scratch->packet_cursor = packet_start;

        for (;;) {
            tile = scratch->packet_cursor;
            scratch->position.vx = position->x.w.i;
            scratch->position.vy = position->y.w.i;
            scratch->position.vz = position->z.w.i;
            scratch->packet_cursor = tile + 1;
            scratch->ot_index = RotTransPers(&scratch->position, &tile->xy, &scratch->depth_cue, &scratch->gte_flag);
            if (scratch->ot_index < 480U) {
                tile->rgb.color = point->color;
                color_value = tile->rgb.channels.r * point->brightness;
                if (color_value < 0) { color_value += 255; }
                tile->rgb.channels.r = color_value >> 8;
                color_value = tile->rgb.channels.g * point->brightness;
                if (color_value < 0) { color_value += 255; }
                tile->rgb.channels.g = color_value >> 8;
                color_value = tile->rgb.channels.b * point->brightness;
                if (color_value < 0) { color_value += 255; }
                tile->rgb.channels.b = color_value >> 8;
                tile->tag.len = 2;
                tile->rgb.channels.code = 0x6A;
                tile->tag.addr = scratch->ordering_table[scratch->ot_index].addr;
                scratch->ordering_table[scratch->ot_index].addr = (u32)tile;
                draw_mode = scratch->packet_cursor;
                scratch->packet_cursor = draw_mode + 1;
                draw_page = GetTPage(0, 1, 0, 0);
                SetDrawMode(draw_mode, 0, 0, draw_page, 0);
                ((GpuLinkTag *)&draw_mode->tag)->addr = scratch->ordering_table[scratch->ot_index].addr;
                scratch->ordering_table[scratch->ot_index].addr = (u32)draw_mode;
            }
            next_node = NODE_HEADER(point)->chain_next;
            if (next_node != 0) {
                next_data = next_node + 1;
                point = next_data;
                position = next_node->position;
                continue;
            }
            break;
        }
        final_render_ctx = render_state->draw_buffer;
        final_render_ctx->packetCursor = scratch->packet_cursor;
        return 0;
    }
}
