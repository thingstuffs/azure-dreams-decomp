#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics/lit_mesh.h"

/* The first face in map slot four supplies the tile effect texture coordinates. */
/* Transform grid tiles into quads and add visible ones to the ordering table. */
void build_visible_tile_quads(MeshEffectObjectBody *tiles, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GameWork *globals = &g_game_work;
    LitMeshFace *style;
    LitMeshQuadPacket *prim;
    s32 x;
    s32 y;
    s32 depth;
    s32 tri_depth;
    u16 z;

    /* BYTES: Both normal components are cleared with one word store. Separate members produce two halfword stores. */
    *(s32 *)&scratch->rotation.vx = 0;
    style = globals->map.cell_faces[4];
    prim = globals->draw_buffer->packetCursor;
    scratch->rotation.vz = -0x1000;
    scratch->ordering_table = &globals->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];

    while (tiles->x != 0) {
        if (tiles->height != 0x8000) {
            x = tiles->x << 6;
            scratch->vertices[0].vx = scratch->vertices[2].vx = x;
            x += 0x40;
            scratch->vertices[1].vx = scratch->vertices[3].vx = x;

            y = tiles->y << 6;
            scratch->vertices[0].vy = scratch->vertices[1].vy = y;
            y += 0x40;
            scratch->vertices[2].vy = scratch->vertices[3].vy = y;

            z = tiles->height;
            scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz = z;

            gte_ldv3(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2]);
            scratch->vertices[3].vz = tiles->height;
            gte_rtpt_b();
            gte_nclip();
            gte_stopz(&scratch->winding);

            if (scratch->winding > 0) {
                gte_stsxy3_g3(prim);
                gte_avsz3();
                gte_stotz(&scratch->sort_depth);
                gte_ldv0(&scratch->vertices[3]);
                tri_depth = scratch->sort_depth;
                tri_depth = tri_depth * 3;
                scratch->sort_depth = tri_depth;

                gte_rtps_b();
                gte_stszotz(&scratch->depth_offset);
                depth = ((s32)scratch->sort_depth +
                         scratch->depth_offset) >> 2;
                scratch->sort_depth = depth;

                if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
                    gte_stsxy(&prim->xy3);
                    NormalColorCol(&scratch->rotation, &globals->view.tint.parts, (CVECTOR *)&prim->color);
                    prim->uv_clut.word = style->uv_clut;
                    prim->uv_page.word = style->uv_page;
                    prim->uv2 = style->normal_uv2.halves.uv2;
                    prim->uv3 = style->uv3_flags.parts.uv3;
                    setlen(prim, GPU_POLY_FT4_LENGTH);
                    AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
                    prim++;
                }
            }
        }
        tiles++;
    }

    globals->draw_buffer->packetCursor = prim;
}
