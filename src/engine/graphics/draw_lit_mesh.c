#include "engine/graphics.h"
#include "engine/graphics/lit_mesh.h"
#include "shared/gpu_packets.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "common.h"
#include "shared/game_work.h"

#include "sdk/libgpu.h"
#include "sdk/libgte.h"

/* Transform, light, and queue visible textured mesh quads for rendering. */
void draw_lit_mesh(void *unused, ObjectPosition *position, LitMeshSprite *mesh, s16 depth_bias)
{
    MATRIX view_matrix;
    LitMeshFace *face;
    LitMeshQuadPacket *prim;
    LitMeshDrawScratch *scratch;
    u16 flags;
    s32 xy;
    u32 second;
    u32 third;
    u32 fourth;
    u32 last;
    GameWork *work = &g_game_work;
    MapVertex *vertex_table = work->map.vertices;
    SVECTOR *normal_table = work->map.surface_planes;

    PushMatrix();
    scratch = (LitMeshDrawScratch *)0x1F800000;
    scratch->scale.vx = mesh->scale[0];
    scratch->scale.vy = mesh->scale[1];
    scratch->scale.vz = mesh->scale[2];
    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i;
    ReadRotMatrix(&view_matrix);
    TransMatrix(&scratch->transform, &scratch->translation);
    RotMatrix((SVECTOR *)&mesh->rotation[0], &scratch->transform);
    if (mesh->flags & SPRITE_FLIP_X) {
        scratch->scale.vx = -scratch->scale.vx;
    }
    if (mesh->flags & SPRITE_FLIP_Y) {
        scratch->scale.vy = -scratch->scale.vy;
    }
    ScaleMatrix(&scratch->transform, &scratch->scale);
    CompMatrix(&view_matrix, &scratch->transform, &scratch->view_transform);
    SetTransMatrix(&scratch->view_transform);
    SetRotMatrix(&scratch->view_transform);
    scratch->ordering_table = &work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    prim = work->draw_buffer->packetCursor;
    mesh->flags |= SPRITE_OFFSCREEN;
    face = work->map.cell_faces[mesh->mesh_index];
    for (;;) {
        /* BYTES: each vertex word is read before the previous one is stored. */
        xy = vertex_table[face->vertex_indices[0]].xy;
        second = face->vertex_indices[1];
        scratch->vertices[0].xy = xy;
        xy = vertex_table[second].xy;
        third = face->vertex_indices[2];
        scratch->vertices[1].xy = xy;
        fourth = face->vertex_indices[3];
        scratch->vertices[2].xy = vertex_table[third].xy;
        xy = vertex_table[fourth].xy;
        scratch->vertices[0].z = vertex_table[face->vertex_indices[0]].z;
        scratch->vertices[1].z = vertex_table[face->vertex_indices[1]].z;
        scratch->vertices[2].z = vertex_table[face->vertex_indices[2]].z;
        last = face->vertex_indices[3];
        scratch->vertices[3].xy = xy;
        scratch->vertices[3].z = vertex_table[last].z;
        scratch->depth = RotAverage4(
            &scratch->vertices[0],
            &scratch->vertices[1],
            &scratch->vertices[2],
            &scratch->vertices[3],
            &prim->xy0,
            &prim->xy1,
            &prim->xy2,
            &prim->xy3,
            &scratch->depth_cue,
            &scratch->gte_flag);
        switch (mesh->flags & (SPRITE_FLIP_X | SPRITE_FLIP_Y)) {
        case 0:
            scratch->clip = NormalClip(prim->xy0, prim->xy1, prim->xy2);
            break;
        case 1:
            scratch->clip = NormalClip(prim->xy1, prim->xy0, prim->xy3);
            break;
        case 2:
            scratch->clip = NormalClip(prim->xy3, prim->xy2, prim->xy1);
            break;
        default:
            scratch->clip = NormalClip(prim->xy2, prim->xy3, prim->xy0);
            break;
        }
        if (scratch->clip > 0) {
            scratch->depth -= depth_bias;
            if (scratch->depth < GPU_ORDER_DEPTH_COUNT) {
                NormalColorCol(
                    &normal_table[face->normal_uv2.halves.normal_index],
                    (CVECTOR *)&mesh->color,
                    (CVECTOR *)&prim->color);
                prim->uv_clut.word = face->uv_clut;
                prim->uv_clut.halves.clut += mesh->clut;
                prim->uv_page.word = face->uv_page;
                if (mesh->tpage_abr != 0) {
                    prim->uv_page.halves.page = mesh->tpage_abr + (prim->uv_page.halves.page & 0xFF9F);
                }
                prim->uv2 = face->normal_uv2.halves.uv2;
                prim->uv3 = face->uv3_flags.parts.uv3;
                SetPolyFT4(prim);
                flags = mesh->flags;
                if (flags & SPRITE_SET_SEMI_TRANS) {
                    if (flags & SPRITE_SEMI_TRANS) {
                        prim->color.c.code |= 2;
                    }
                }
                AddPrim(&scratch->ordering_table[scratch->depth], prim);
                prim++;
                mesh->flags &= ~SPRITE_OFFSCREEN;
            }
        }
        if (face->uv3_flags.parts.kind == 1 && face->uv3_flags.parts.flags < 0) {
            break;
        }
        face++;
    }
    PopMatrix();
    work->draw_buffer->packetCursor = prim;
}
