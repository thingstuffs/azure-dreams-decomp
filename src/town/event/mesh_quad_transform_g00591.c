#include "engine/graphics/sprite_scratch.h"
/* Transforms vectors and mesh quads and queues quads with randomized vertex colors. */
#include "town/event/mesh_quad_transform_g00591.h"
#include "shared/gpu_packets.h"
#include "town/event.h"
#include "town/menu.h"
#include "town/menu/line_effects.h"

/* Copies three spaced halfwords into contiguous fields. */
void narrow_vector_to_svector(SVECTOR *dst, VECTOR *src) {
    dst->vx = src->vx;
    dst->vy = src->vy;
    dst->vz = src->vz;
}

/* Apply rotation, scale, and translation to a vector and copy the result back. */
void transform_vector(MeshQuadRecord *mesh, SVECTOR *vector, VECTOR *transformed) {
    s32 flags;
    MATRIX *transform = &LINKED_SPRITE_SCRATCH->matrix.transform;

    TransMatrix(transform, &mesh_transform_translation);
    RotMatrix(&mesh->rotation, transform);
    ScaleMatrix(transform, &mesh->scale);
    SetRotMatrix(transform);
    SetTransMatrix(transform);
    RotTrans(vector, transformed, &flags);
    narrow_vector_to_svector(vector, transformed);
}

/* Transform mesh quads to the given origin and queue each as a translucent four-point line in random masked colors. */
void queue_random_colored_mesh_lines(MeshQuadRecord *mesh, Fixed1616 origin[3])
{
    SpriteLinkedScratch *scratch;
    GpuContext *initial_state;
    SVECTOR *vertices;
    u32 *color_masks;
    s16 *quad_indices;
    SVECTOR *vertex_0;
    SVECTOR *vertex_1;
    SVECTOR *vertex_2;
    SVECTOR *vertex_3;
    VECTOR *vertex_work;
    GpuContext *render_state;
    GameWork *render_state_ptr;
    MenuLineG4 *quad;
    DR_MODE *draw_mode;
    s32 random_factor;

    quad_indices = mesh->quad_indices;
    vertices = mesh->vertices;
    render_state_ptr = &g_game_work;
    initial_state = render_state_ptr->draw_buffer;
    color_masks = mesh->color_masks;
    scratch = LINKED_SPRITE_SCRATCH;
    scratch->ordering_table = &initial_state->orderTag[GPU_ORDER_DEPTH_BASE];

    if (*quad_indices != -1) {
        vertex_0 = &scratch->vertices[0];
        vertex_1 = &scratch->vertices[1];
        vertex_2 = &scratch->vertices[2];
        vertex_3 = &scratch->vertices[3];
        vertex_work = &scratch->translation;

        do {
            render_state = render_state_ptr->draw_buffer;
            quad = render_state->packetCursor;
            render_state->packetCursor = quad + 1;

            random_factor = rand();
            quad->vertices[0].color.word = (random_factor * rand()) & color_masks[0];
            random_factor = rand();
            quad->vertices[1].color.word = (random_factor * rand()) & color_masks[1];
            random_factor = rand();
            quad->vertices[2].color.word = (random_factor * rand()) & color_masks[2];
            random_factor = rand();
            quad->vertices[3].color.word = (random_factor * rand()) & color_masks[3];

            SetLineG4(quad);
            SetSemiTrans(quad, 1);

            copy_vertex_xyz(vertex_0, &vertices[quad_indices[0]]);
            copy_vertex_xyz(vertex_1, &vertices[quad_indices[1]]);
            copy_vertex_xyz(vertex_2, &vertices[quad_indices[2]]);
            copy_vertex_xyz(vertex_3, &vertices[quad_indices[3]]);

            PushMatrix();
            transform_vector(mesh, vertex_0, vertex_work);
            transform_vector(mesh, vertex_1, vertex_work);
            transform_vector(mesh, vertex_2, vertex_work);
            transform_vector(mesh, vertex_3, vertex_work);
            PopMatrix();

            add_position_to_vertex(vertex_0, origin);
            add_position_to_vertex(vertex_1, origin);
            add_position_to_vertex(vertex_2, origin);
            add_position_to_vertex(vertex_3, origin);

            scratch->ordering_depth = RotTransPers4(
                vertex_0, vertex_1, vertex_2, vertex_3,
                &scratch->screen[0].word, &scratch->screen[1].word,
                &scratch->screen[2].word, &scratch->screen[3].word,
                &scratch->depth_cue, &scratch->gte_flag) - 0x30;

            quad->vertices[0].x = scratch->screen[0].point.x;
            quad->vertices[0].y = scratch->screen[0].point.y;
            quad->vertices[1].x = scratch->screen[1].point.x;
            quad->vertices[1].y = scratch->screen[1].point.y;
            quad->vertices[2].x = scratch->screen[2].point.x;
            quad->vertices[2].y = scratch->screen[2].point.y;
            quad->vertices[3].x = scratch->screen[3].point.x;
            quad->vertices[3].y = scratch->screen[3].point.y;

            if (scratch->ordering_depth >= GPU_ORDER_DEPTH_COUNT)
                scratch->ordering_depth = 0x1DF;
            if (scratch->ordering_depth < 0)
                scratch->ordering_depth = 0;

            render_state = render_state_ptr->draw_buffer;
            draw_mode = render_state->packetCursor;
            render_state->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 1, 0,
                          GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0x140, 0), 0);

            addPrim(&scratch->ordering_table[scratch->ordering_depth], draw_mode);
            addPrim(&scratch->ordering_table[scratch->ordering_depth], quad);

            render_state = render_state_ptr->draw_buffer;
            draw_mode = render_state->packetCursor;
            render_state->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 1, 0,
                          GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x140, 0), 0);

            quad_indices += 4;
            addPrim(&scratch->ordering_table[scratch->ordering_depth], draw_mode);
        } while (*quad_indices != -1);
    }
}
