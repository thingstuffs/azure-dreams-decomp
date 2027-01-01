#include "engine/graphics.h"
#include "engine/graphics/lit_mesh.h"
#include "shared/gpu_packets.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "common.h"
#include "shared/game_work.h"

#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "shared/object_node.h"
#include "slus.h"

/* Draw each linked mesh from its node position and signed depth bias. */
int draw_linked_lit_meshes(void *object, ObjectPosition *position, LitMeshSprite *mesh) {
    void *current = object;
    ObjectNodeHeader *next_node;

    do {
        draw_lit_mesh(current, position, mesh, mesh->depth_bias);
        next_node = NODE_HEADER(current)->chain_next;
        current = NODE_BODY(next_node);
        if (next_node == NULL)
            break;
        position = next_node->position;
        mesh = (LitMeshSprite *)next_node->sprite;
    } while (1);

    return 0;
}

/* Transform, light, and queue visible textured mesh quads for rendering. */
void draw_lit_mesh(void *unused, ObjectPosition *position, LitMeshSprite *mesh, s16 depth_bias) {
    MATRIX view_matrix;
    LitMeshFace *face;
    LitMeshQuadPacket *prim;
    LitMeshDrawScratch *scratch;
    u16 flags;
    s32 xy;
    u32 vertex1_index;
    u32 vertex2_index;
    u32 vertex3_index;
    u32 last_index;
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
    CompMatrix(&view_matrix, &scratch->transform, &scratch->composed_transform);
    SetTransMatrix(&scratch->composed_transform);
    SetRotMatrix(&scratch->composed_transform);
    scratch->ordering_table = &work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    prim = work->draw_buffer->packetCursor;
    mesh->flags |= SPRITE_OFFSCREEN;
    face = work->map.cell_faces[mesh->mesh_index];
    for (;;) {
        vertex1_index = face->vertex_indices[1];
        scratch->vertices[0].packed.xy = vertex_table[face->vertex_indices[0]].xy.word;
        vertex2_index = face->vertex_indices[2];
        scratch->vertices[1].packed.xy = vertex_table[vertex1_index].xy.word;
        vertex3_index = face->vertex_indices[3];
        scratch->vertices[2].packed.xy = vertex_table[vertex2_index].xy.word;
        /* Read before the three depths, stored after them. */
        xy = vertex_table[vertex3_index].xy.word;
        scratch->vertices[0].packed.z = vertex_table[face->vertex_indices[0]].z;
        scratch->vertices[1].packed.z = vertex_table[face->vertex_indices[1]].z;
        scratch->vertices[2].packed.z = vertex_table[face->vertex_indices[2]].z;
        last_index = face->vertex_indices[3];
        scratch->vertices[3].packed.xy = xy;
        scratch->vertices[3].packed.z = vertex_table[last_index].z;
        scratch->depth = RotAverage4(
            &scratch->vertices[0].vector,
            &scratch->vertices[1].vector,
            &scratch->vertices[2].vector,
            &scratch->vertices[3].vector,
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
        case SPRITE_FLIP_X:
            scratch->clip = NormalClip(prim->xy1, prim->xy0, prim->xy3);
            break;
        case SPRITE_FLIP_Y:
            scratch->clip = NormalClip(prim->xy3, prim->xy2, prim->xy1);
            break;
        default:
            scratch->clip = NormalClip(prim->xy2, prim->xy3, prim->xy0);
            break;
        }
        if (scratch->clip > 0) {
            scratch->depth -= depth_bias;
            if (scratch->depth < GPU_ORDER_DEPTH_LIMIT) {
                NormalColorCol(
                    &normal_table[face->normal_uv2.halves.normal_index],
                    &mesh->color.c,
                    &prim->color.c);
                prim->uv_clut.word = face->uv_clut;
                prim->uv_clut.halves.attr += mesh->clut;
                prim->uv_page.word = face->uv_page;
                if (mesh->tpage_abr != 0) {
                    prim->uv_page.halves.attr = mesh->tpage_abr + (prim->uv_page.halves.attr & ~BLEND_MASK);
                }
                prim->uv2 = face->normal_uv2.halves.uv2;
                prim->uv3 = face->uv3_flags.parts.uv3;
                SetPolyFT4(prim);
                flags = mesh->flags;
                if (flags & SPRITE_SET_SEMI_TRANS) {
                    if (flags & SPRITE_SEMI_TRANS) {
                        prim->color.c.cd |= GPU_CODE_SEMI_TRANS;
                    }
                }
                AddPrim(&scratch->ordering_table[scratch->depth], prim);
                prim++;
                mesh->flags &= ~SPRITE_OFFSCREEN;
            }
        }
        if (face->uv3_flags.parts.group_counts == LIT_FACE_LAST_WITHOUT_SKIP && face->uv3_flags.parts.flags < 0) {
            break;
        }
        face++;
    }
    PopMatrix();
    work->draw_buffer->packetCursor = prim;
}
