#include "shared/gpu_packets.h"
#include "dungeon/level/movement_limits.h"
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
void build_visible_tile_quads(TileCoordinateRecord *tiles, struct ObjectPosition *unused_position,
                              struct SpriteFrameState *unused_sprite) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GameWork *globals = &g_game_work;
    LitMeshFace *face;
    LitMeshQuadPacket *prim;
    s32 x;
    s32 y;
    s32 depth;
    s32 tri_depth;
    u16 z;

    scratch->rotation.packed.xy = 0;
    face = globals->map.cell_faces[4];
    prim = globals->draw_buffer->packetCursor;
    scratch->rotation.packed.z = -ONE;
    scratch->ordering_table = &globals->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];

    while (tiles->tile_x != 0) {
        z = tiles->quad_z_or_skip;
        if (z != MESH_TILE_SKIP_HEIGHT) {
            x = tiles->tile_x << TILE_SHIFT;
            scratch->vertices[0].vx = scratch->vertices[2].vx = x;
            x += TILE_SIZE;
            scratch->vertices[1].vx = scratch->vertices[3].vx = x;

            y = tiles->tile_y << TILE_SHIFT;
            scratch->vertices[0].vy = scratch->vertices[1].vy = y;
            y += TILE_SIZE;
            scratch->vertices[2].vy = scratch->vertices[3].vy = y;

            z = tiles->quad_z_or_skip;
            scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz = z;

            gte_ldv3(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2]);
            scratch->vertices[3].vz = tiles->quad_z_or_skip;
            gte_rtpt_b();
            gte_nclip();
            gte_stopz(&scratch->winding);

            if (scratch->winding > 0) {
                gte_stsxy3_g3(prim);
                gte_avsz3();
                gte_stotz(&scratch->sort_depth);
                gte_ldv0(&scratch->vertices[3]);
                tri_depth = scratch->sort_depth;
                tri_depth *= 3;
                scratch->sort_depth = tri_depth;

                gte_rtps_b();
                gte_stszotz(&scratch->depth_offset);
                depth = (scratch->sort_depth + scratch->depth_offset) >> 2;
                scratch->sort_depth = depth;

                if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
                    gte_stsxy(&prim->xy3);
                    NormalColorCol(&scratch->rotation.vector, &globals->view.tint.c, &prim->color.c);
                    prim->uv_clut.word = face->uv_clut;
                    prim->uv_page.word = face->uv_page;
                    prim->uv2 = face->normal_uv2.halves.uv2;
                    prim->uv3 = face->uv3_flags.parts.uv3;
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
