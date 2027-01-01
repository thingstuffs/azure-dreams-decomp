#include "shared/gpu_packets.h"
#include "town/menu/line_effects.h"
#include "common.h"
#include "sdk/libgte.h"
#include "shared/game_work.h"
#include "town/menu/motion.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"

#define SCALE255(value) ((u32)(value) / COLOR_CHANNEL_MAX)

#include "town/menu.h"

/* Draw two translucent triangle outlines through the effect's six child positions, in random colors scaled by its
 * intensity. */
void draw_random_tinted_triangle_outlines(struct DoorTransitionEffect *effect) {
    GpuContext **render_ctx_addr = &g_game_work.draw_buffer;
    s32 vertex_index = 0;
    u32 rgb_mask = 0xFFFFFF;
    MenuLineScratch *scratch = (MenuLineScratch *)0x1F800000;
    s32 intensity;
    MenuLineG4 *outline;
    s32 random_value;
    s32 random_color;

    intensity = effect->intensity;
    scratch->ordering_table = &(*render_ctx_addr)->orderTag[GPU_ORDER_DEPTH_BASE];
    do {
        GpuContext *render_ctx = *render_ctx_addr;
        DR_MODE *draw_mode;

        outline = render_ctx->packetCursor;
        render_ctx->packetCursor = (outline + 1);
        random_value = rand();
        outline->vertices[0].color.word = (random_value * rand()) & rgb_mask;
        random_value = rand();
        outline->vertices[1].color.word = (random_value * rand()) & rgb_mask;
        random_value = rand();
        outline->vertices[2].color.word = (random_value * rand()) & rgb_mask;
        random_value = rand();
        random_color = random_value * rand();
        outline->vertices[3].color.word = random_color & rgb_mask;

        outline->vertices[0].color.c.r = SCALE255(outline->vertices[0].color.c.r * intensity);
        outline->vertices[0].color.c.g = SCALE255(outline->vertices[0].color.c.g * intensity);
        outline->vertices[0].color.c.b = SCALE255(outline->vertices[0].color.c.b * intensity);
        outline->vertices[1].color.c.r = SCALE255(outline->vertices[1].color.c.r * intensity);
        outline->vertices[1].color.c.g = SCALE255(outline->vertices[1].color.c.g * intensity);
        outline->vertices[1].color.c.b = SCALE255(outline->vertices[1].color.c.b * intensity);
        outline->vertices[2].color.c.r = SCALE255(outline->vertices[2].color.c.r * intensity);
        outline->vertices[2].color.c.g = SCALE255(outline->vertices[2].color.c.g * intensity);
        outline->vertices[2].color.c.b = SCALE255(outline->vertices[2].color.c.b * intensity);
        outline->vertices[3].color.c.r = outline->vertices[0].color.c.r;
        outline->vertices[3].color.c.g = outline->vertices[0].color.c.g;
        outline->vertices[3].color.c.b = outline->vertices[0].color.c.b;
        SetLineG4(outline);
        SetSemiTrans(outline, GPU_SEMITRANS_ON);

        copy_position_to_vertex(&scratch->vertices[0], &effect->children[vertex_index]->position->x);
        copy_position_to_vertex(&scratch->vertices[1], &effect->children[vertex_index + 1]->position->x);
        copy_position_to_vertex(&scratch->vertices[2], &effect->children[vertex_index + 2]->position->x);
        copy_vertex_xyz(&scratch->vertices[3], &scratch->vertices[0]);
        scratch->depth =
            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                          &scratch->screen[0].word, &scratch->screen[1].word, &scratch->screen[2].word,
                          &scratch->screen[3].word, &scratch->interp, &scratch->flag) -
            48;

        outline->vertices[0].x = scratch->screen[0].parts.x;
        outline->vertices[0].y = scratch->screen[0].parts.y;
        outline->vertices[1].x = scratch->screen[1].parts.x;
        outline->vertices[1].y = scratch->screen[1].parts.y;
        outline->vertices[2].x = scratch->screen[2].parts.x;
        outline->vertices[2].y = scratch->screen[2].parts.y;
        outline->vertices[3].x = scratch->screen[3].parts.x;
        outline->vertices[3].y = scratch->screen[3].parts.y;
        if (scratch->depth >= GPU_ORDER_DEPTH_COUNT)
            scratch->depth = GPU_ORDER_LAST_DEPTH;
        if (scratch->depth < 0)
            scratch->depth = 0;
        AddPrim(scratch->ordering_table + scratch->depth, outline);
        vertex_index += 3;
        render_ctx = *render_ctx_addr;
        draw_mode = render_ctx->packetCursor;
        render_ctx->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 1, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 320, 0), NULL);
        AddPrim(scratch->ordering_table + scratch->depth, draw_mode);
    } while (vertex_index < DOOR_CHILD_COUNT);
}
