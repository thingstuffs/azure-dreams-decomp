#include "dungeon/effect/particle.h"
#include "shared/gpu_packets.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/offset_parent.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect.h"

/* Projects two vertical points per linked node and queues a textured quad using the node's tile index. */
s32 project_linked_vertical_point_quads(DirectionalEffectWork *current_effect, ObjectPosition *position,
                                        struct SpriteFrameState *unused_sprite) {
    SVECTOR world_pos;
    DVECTOR screen_points[2];
    s32 projection_outputs[2]; /* the depth cue and the flag that RotTransPers returns both go to the first word,
                                * which later holds the half width */
    DirectionalEffectWork *effect;
    GameWork *work;
    DVECTOR *screen_base;
    s32 *scratch_base;
    DVECTOR *screen_cursor;
    s32 point_index;
    u32 ordering_index;
    s32 height;
    VerticalQuadSlot *slot;
    POLY_FT4 *primitive;
    GpuContext *draw_buffer;
    s32 uv;
    s32 uv_low;
    s32 uv_high;
    ObjectNodeHeader *node;
    u16 half_width;
    u16 center_x;
    work = &g_game_work;
    screen_base = screen_points;
    scratch_base = projection_outputs;
loop:
    effect = current_effect;
    world_pos.vx = position->x.w.i;
    world_pos.vy = position->y.w.i;
    world_pos.vz = position->z.w.i - 32;
    point_index = 0;
    screen_cursor = screen_base;
    while (point_index < 2) {
        ordering_index =
            RotTransPers(&world_pos, (s32 *)screen_cursor, scratch_base, scratch_base);
        ordering_index -= 8;
        screen_cursor++;
        point_index++;
        world_pos.vz += 64;
    }

    height = screen_points[0].vy - screen_points[1].vy;
    if (ordering_index < GPU_ORDER_DEPTH_LIMIT) {
        draw_buffer = work->draw_buffer;
        slot = draw_buffer->packetCursor;
        draw_buffer->packetCursor = slot + 1;
        primitive = &slot->quad;
        /* Initialize all three channels and the code byte in one word. */
        primitive->color.word = COLOR_BRIGHT_GRAY;
        SetPolyFT4(primitive);
        SetSemiTrans(primitive, GPU_SEMITRANS_ON);
        primitive->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
        primitive->clut = GetClut(32, EFFECT_PALETTE_ROW_Y);

        projection_outputs[0] = height >> 1;
        center_x = screen_points[0].vx;
        half_width = projection_outputs[0];
        primitive->x0 = primitive->x1 = center_x + half_width;
        primitive->x2 = primitive->x3 = screen_points[0].vx - half_width;
        primitive->y0 = primitive->y2 = screen_points[0].vy;
        primitive->y1 = primitive->y3 = screen_points[1].vy;

        uv = (u8)effect->frame;
        uv = (uv & 3) << 5;
        uv_low = uv - EFFECT_STRIP_U_ORIGIN;
        uv_high = uv - 0x61;
        primitive->u0 = primitive->u1 = uv_low;
        primitive->u2 = primitive->u3 = uv_high;

        uv = (effect->frame >> 2) << 5;
        uv_low = uv - 0x80;
        uv_high = uv - 0x61;
        primitive->v0 = primitive->v2 = uv_low;
        primitive->v1 = primitive->v3 = uv_high;

        addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ordering_index], primitive);
    }

    node = NODE_HEADER(current_effect)->chain_next;
    if (node != NULL) {
        effect = NODE_BODY(node);
        current_effect = effect;
        position = node->position;
        goto loop;
    }
    return 0;
}
