#include "dungeon/effect/sprite/render_rotated_grid_surface.h"
#include "dungeon/effect/sprite.h"

enum { GRID_AXIS_VERTICES = 16 };


/* Projects a rotated 16-by-16 vertex grid and queues its textured quads for each linked object. */
s32 render_rotated_grid_surface(DirectionalGridEffectBody *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    DirectionalGridEffectBody *grid;
    GameWork *work = &g_game_work;
    SVECTOR source[GRID_AXIS_VERTICES];
    SVECTOR rotated[GRID_AXIS_VERTICES];
    s32 screen[16][16];
    VertexTransformRequest transform;
    s32 perspective;
    s32 clip_flags;
    ObjectNodeHeader *next_node;
    PolyFT4 *quad;
    GpuContext *context;
    s32 ring;
    s32 side;
    s32 i;
    s32 *row;
    s32 origin = -720;
    s32 origin_x;

    for (;;) {
        grid = body;
        for (i = 15; i >= 0; i--) {
            source[i].vy = origin + i * 96;
        }
        transform.rotation.vx = transform.rotation.vy = 0;
        transform.translation = grid->origin;
        transform.rotation_mode = 0;
        for (ring = 7; ring >= 0; ring--) {
            transform.rotation.vz = grid->entries[ring].angle;
            transform.source = &source[ring];
            transform.destination = &rotated[ring];
            transform.count = (8 - ring) * 2;
            origin_x = grid->origin.vx;
            source[0].vx = (origin_x + ring) << 6;
            for (i = ring; i < ring + transform.count; i++) {
                source[i].vx = origin + ring * 96;
                source[i].vz = grid->entries[ring].height;
            }
            for (side = 0; side < 4; side++) {
                transform_rotated_vertices(&transform);
                switch (side) {
                case 0:
                    for (i = ring; i < ring + transform.count; i++) {
                        RotTransPers(&rotated[i], &screen[ring][i],
                                     &perspective, &clip_flags);
                    }
                    break;
                case 1:
                    for (i = ring; i < ring + transform.count; i++) {
                        RotTransPers(&rotated[i],
                                     &screen[from_end(ring * 2 + transform.count, i + 1)][ring],
                                     &perspective, &clip_flags);
                    }
                    break;
                case 2:
                    for (i = ring; i < ring + transform.count; i++) {
                        row = screen[ring + transform.count - 1];
                        RotTransPers(&rotated[i],
                                     &row[from_end(ring * 2 + transform.count, i + 1)],
                                     &perspective, &clip_flags);
                    }
                    break;
                case 3:
                    for (i = ring; i < ring + transform.count; i++) {
                        RotTransPers(&rotated[i],
                                     &screen[i][ring + transform.count - 1],
                                     &perspective, &clip_flags);
                    }
                    break;
                }
                transform.rotation.vz += ANGLE_QUARTER_TURN;
            }
        }
        for (side = 0; side < 15; side++) {
            for (i = 0; i < 15; i++) {
                context = work->draw_buffer;
                quad = context->packetCursor;
                context->packetCursor = quad + 1;
                quad->colorCode = grid->color;
                SetPolyFT4((struct POLY_FT4 *)quad);
                SetSemiTrans(quad, 1);
                quad->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, 0x300, 0x100);
                quad->clut = GetClut(0x10, 0x1F8);
                quad->xy0 = screen[i][side];
                quad->xy1 = screen[i][side + 1];
                quad->xy2 = screen[i + 1][side];
                quad->xy3 = screen[i + 1][side + 1];
                quad->u0 = quad->u1 = 0xC0;
                quad->u2 = quad->u3 = 0xDF;
                quad->v0 = quad->v2 = 0;
                quad->v1 = quad->v3 = 0x1F;
                addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], quad);
            }
        }
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == NULL) {
            break;
        }
        body = NODE_BODY(next_node);
    }
    return 0;
}
