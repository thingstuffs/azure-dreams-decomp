#include "dungeon/effect/particle.h"
#include "shared/gpu_packets.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/offset_parent.h"
#include "dungeon/effect/sprite.h"


/* Projects two vertical points per linked node and queues a textured quad using the node's tile index. */
s32 project_linked_vertical_point_quads(DirectionalEffectWork *sprite_data, ObjectPosition *position, struct SpriteFrameState *unused_sprite)
{
    SVECTOR world_pos;
    DVECTOR screen_points[2];
    s32 projection_outputs[2]; /* depth cue and flag of RotTransPers; the first word then holds the half width */
    DirectionalEffectWork *effect;
    GameWork *work;
    DVECTOR *screen_base;
    s32 *scratch_base;
    DVECTOR *screen_cursor;
    s32 point_index;
    u32 ordering_index;
    s32 width;
    VerticalQuadSlot *slot;
    POLY_FT4 *primitive;
    GpuContext *state;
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
    effect = sprite_data;
    world_pos.vx = position->x.w.i;
    world_pos.vy = position->y.w.i;
    world_pos.vz = position->z.w.i - 0x20;
    point_index = 0;
    screen_cursor = screen_base;
    while (point_index < 2) {
        ordering_index =
            RotTransPers(&world_pos, (s32 *)screen_cursor, scratch_base, scratch_base);
        ordering_index -= 8;
        screen_cursor++;
        point_index++;
        world_pos.vz += 0x40;
    }

    width = screen_points[0].vy - screen_points[1].vy;
    if (ordering_index < GPU_ORDER_DEPTH_LIMIT) {
        state = work->draw_buffer;
        slot = state->packetCursor;
        state->packetCursor = slot + 1;
        primitive = &slot->quad;
        /* Initialize all three channels and the code byte in one word. */
        *(u32 *)&primitive->r0 = 0x00C0C0C0;
        SetPolyFT4(primitive);
        SetSemiTrans(primitive, 1);
        primitive->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x2C0, 0x100);
        primitive->clut = GetClut(0x20, 0x1F8);

        projection_outputs[0] = width >> 1;
        center_x = screen_points[0].vx;
        half_width = projection_outputs[0];
        primitive->x0 = primitive->x1 = center_x + half_width;
        primitive->x2 = primitive->x3 = screen_points[0].vx - half_width;
        primitive->y0 = primitive->y2 = screen_points[0].vy;
        primitive->y1 = primitive->y3 = screen_points[1].vy;

        uv = (u8)effect->frame;
        uv = (uv & 3) << 5;
        uv_low = uv - 0x80;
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

    node = NODE_HEADER(sprite_data)->chain_next;
    effect = NODE_BODY(node);
    sprite_data = effect;
    if (node != 0) {
        position = node->position;
        goto loop;
    }
    {
        return 0;
    }
}
