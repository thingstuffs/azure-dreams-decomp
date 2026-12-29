#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics/sprite_visibility.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "engine/object.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "shared/vector.h"
#include "slus/data.h"
#include "shared/sprite_part_command.h"
#include "sdk/libgpu_packets.h"

/* Project each linked town sprite once. If its depth is in range, draw its
 * textured parts. Within COPY_RANGE of the centre on both axes, repeat the
 * part list four times with offset origins and quarter RGB. */

enum {
    ORIGINAL_PASS = 0,
    DIMMED_COPIES = 4,
    COPY_RANGE = 0x330,
    COPY_DEPTH = 10,
    COPY_RGB_DIVISOR = 4,
    COPY_FOCAL_LENGTH = 512,
    SPRITE_CLUT_SHIFT = 16
};

static __inline__ void project_sprite_and_set_depths(SpriteLinkedScratch *scratch,
                                                     const ObjectPosition *position,
                                                     SpriteFrameState *render_state,
                                                     MATRIX *fixed_transform, MATRIX *effect_view)
{
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    scratch->ordering_depth = RotTransPers(&scratch->position, &scratch->screen_origin.word,
                                           &scratch->depth_cue, &scratch->gte_flag);

    /* Assume off screen until any pass queues a part. */
    render_state->flags |= SPRITE_OFFSCREEN;

    /* Use four times the projected depth as Z for all three transforms.
     * sprite_scaled_depth_word[0] aliases sprite_projection_matrix.t[2]. */
    /* BYTES: With the two matrices named here and not passed in, the code differs. */
    fixed_transform->t[2] = effect_view->t[2] =
        sprite_scaled_depth_word[0] = scratch->ordering_depth * SPRITE_Z_PER_OTZ;

    /* Apply the depth bias only to the ordering bucket. */
    scratch->ordering_depth -= render_state->depth_bias;
}

/* Scale this copy's amplitude by the sine of the viewing angle on one axis. */
static __inline__ s32 copy_displacement(s32 distance, s32 pass)
{
    s32 sine = rsin(ratan2(distance, COPY_FOCAL_LENGTH));

    return sprite_copy_offset_amplitudes[pass] * sine / ONE;
}

static __inline__ void compose_sprite_view(SpriteLinkedScratch *scratch, MATRIX *view)
{
    CompMatrix(view, &scratch->work_matrix, &scratch->matrix.transform);
}

static __inline__ void set_sprite_transform(SpriteLinkedScratch *scratch, const SpriteFrameState *render_state,
                                            s32 pass)
{
    scratch->work_angles.vx = render_state->angle_x;
    scratch->work_angles.vy = render_state->angle_y;
    scratch->work_angles.vz = render_state->angle_z;

    /* Save the pivot in sprite_offset. The matrix translation adds it back after rotation. */
    scratch->sprite_offset.vx = scratch->work_matrix.t[0] = render_state->offset_x;
    scratch->sprite_offset.vy = scratch->work_matrix.t[1] = render_state->offset_y;
    RotMatrix(&scratch->work_angles, &scratch->work_matrix);

    if (pass != ORIGINAL_PASS) {
        if (sprite_transform_copy_flags[pass] != 0) {
            compose_sprite_view(scratch, &sprite_fixed_transform_matrix);
        } else {
            compose_sprite_view(scratch, &effect_view_matrix);
        }
    } else {
        compose_sprite_view(scratch, &sprite_projection_matrix);
    }

    SetTransMatrix(&scratch->matrix.transform);
    SetRotMatrix(&scratch->matrix.transform);
}

static __inline__ void set_sprite_columns(SpriteLinkedScratch *scratch, s16 first, s16 second)
{
    scratch->vertices[0].vx = scratch->vertices[2].vx = first;
    scratch->vertices[1].vx = scratch->vertices[3].vx = second;
}

static __inline__ void set_sprite_rows(SpriteLinkedScratch *scratch, s16 first, s16 second)
{
    scratch->vertices[0].vy = scratch->vertices[1].vy = first;
    scratch->vertices[2].vy = scratch->vertices[3].vy = second;
}

static __inline__ void build_sprite_vertices(SpriteLinkedScratch *scratch, const SpritePartCommand *record)
{
    s16 x_edge;
    s16 y_edge;

    scratch->uv_u_start = record->data.texture.u0;
    scratch->uv_v_start = record->data.texture.v0;
    scratch->uv_u_extent = record->data.texture.width;
    scratch->uv_v_extent = record->data.texture.height;

    /* A part flip and a sprite flip on the same axis cancel. */
    if ((record->flags ^ scratch->context_flags) & SPRITE_PART_FLIP_X) {
        x_edge = -record->offset_x - scratch->sprite_offset.vx;
        set_sprite_columns(scratch, x_edge, x_edge - scratch->uv_u_extent);
    } else {
        x_edge = record->offset_x - scratch->sprite_offset.vx;
        set_sprite_columns(scratch, x_edge, x_edge + scratch->uv_u_extent);
    }

    if ((record->flags ^ scratch->context_flags) & SPRITE_PART_FLIP_Y) {
        y_edge = -record->offset_y - scratch->sprite_offset.vy;
        set_sprite_rows(scratch, y_edge, y_edge - scratch->uv_v_extent);
    } else {
        y_edge = record->offset_y - scratch->sprite_offset.vy;
        set_sprite_rows(scratch, y_edge, y_edge + scratch->uv_v_extent);
    }

    scratch->vertices[0].vz = scratch->vertices[1].vz =
        scratch->vertices[2].vz = scratch->vertices[3].vz = 0;
}

/* Store the projected corner plus the sprite origin in the packet. */
#define PLACE_SPRITE_CORNER(work, index, out_x, out_y) { \
    (out_x) = (work)->screen[index].point.x + (work)->screen_origin.point.x; \
    (out_y) = (work)->screen[index].point.y + (work)->screen_origin.point.y; \
}

static __inline__ void project_sprite_quad(SpriteQuadPacket *prim, SpriteLinkedScratch *scratch)
{
    RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                  &scratch->vertices[2], &scratch->vertices[3],
                  &scratch->screen[0].word, &scratch->screen[1].word,
                  &scratch->screen[2].word, &scratch->screen[3].word,
                  &scratch->depth_cue, &scratch->gte_flag);

    /* Anchor each projected corner at the current image. */
    PLACE_SPRITE_CORNER(scratch, 0, prim->xy0.parts.x, prim->xy0.parts.y);
    PLACE_SPRITE_CORNER(scratch, 1, prim->xy1.parts.x, prim->xy1.parts.y);
    PLACE_SPRITE_CORNER(scratch, 2, prim->xy2.parts.x, prim->xy2.parts.y);
    PLACE_SPRITE_CORNER(scratch, 3, prim->xy3.parts.x, prim->xy3.parts.y);
}

#undef PLACE_SPRITE_CORNER

/* Back up just one texel when bit 8 is set, even for sums above 256. */
static __inline__ void store_sprite_uv_end(s32 *extent, s32 end)
{
    *extent = end;
    if (*extent & SPRITE_UV_OVERFLOW_BIT) {
        (*extent)--;
    }
}

static __inline__ void set_sprite_uv1_and_page(SpriteQuadPacket *prim, const SpriteLinkedScratch *scratch,
                                               const SpriteFrameState *render_state,
                                               const SpritePartCommand *record, u16 blend_bits)
{
    prim->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;

    /* Apply any sprite blend override before setting the extra bit for copies. */
    if (render_state->tpage_abr != 0) {
        prim->tex1.halves.attr = (render_state->tpage_abr + (record->tpage & ~BLEND_MASK)) | blend_bits;
    } else {
        prim->tex1.halves.attr = record->tpage | blend_bits;
    }
}

static __inline__ void set_sprite_color_and_code(SpriteQuadPacket *prim, const SpriteLinkedScratch *scratch,
                                                 SpriteFrameState *render_state,
                                                 const SpritePartCommand *record, s32 pass)
{
    /* Force the semi-transparency bit on copies. The original allows a sprite override. */
    render_state->color.c.code = record->code;
    if (pass != ORIGINAL_PASS) {
        render_state->color.c.code |= GPU_CODE_SEMI_TRANS;
    } else if (scratch->context_flags & SPRITE_SET_SEMI_TRANS) {
        if (scratch->context_flags & SPRITE_SEMI_TRANS) {
            render_state->color.c.code |= GPU_CODE_SEMI_TRANS;
        } else {
            render_state->color.c.code &= ~GPU_CODE_SEMI_TRANS;
        }
    }

    if (scratch->context_flags & SPRITE_SHADE_TEXTURE) {
        render_state->color.c.code &= ~GPU_CODE_RAW_TEXTURE;
    } else {
        render_state->color.c.code |= GPU_CODE_RAW_TEXTURE;
    }

    /* Dim only the copies. Keep the sprite tint intact for later parts and passes. */
    prim->color.word = render_state->color.word;
    if (pass != ORIGINAL_PASS) {
        prim->color.c.r /= COPY_RGB_DIVISOR;
        prim->color.c.g /= COPY_RGB_DIVISOR;
        prim->color.c.b /= COPY_RGB_DIVISOR;
    }
}

static __inline__ void fill_sprite_packet(SpriteQuadPacket *prim, SpriteLinkedScratch *scratch,
                                          SpriteFrameState *render_state, const SpritePartCommand *record,
                                          s32 pass)
{
    /* Reuse the size slots for the far edges, then pack V above U. */
    store_sprite_uv_end(&scratch->uv_u_extent, scratch->uv_u_extent + scratch->uv_u_start);
    store_sprite_uv_end(&scratch->uv_v_extent, scratch->uv_v_extent + scratch->uv_v_start);
    scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
    scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;

    /* Corner 0 combines the sprite and part CLUT values. Corner 1 carries the page. */
    prim->tex0.word = scratch->uv_v_start + scratch->uv_u_start
                    + ((render_state->clut + record->clut) << SPRITE_CLUT_SHIFT);
    if (pass != ORIGINAL_PASS) {
        set_sprite_uv1_and_page(prim, scratch, render_state, record, BLEND_ADD);
    } else {
        set_sprite_uv1_and_page(prim, scratch, render_state, record, 0);
    }
    prim->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
    prim->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

    /* X and Y are tested one by one: on an axis that comes out reversed on the screen, the two far corners give up
     * one texel. */
    if (prim->xy0.parts.x > prim->xy3.parts.x) {
        prim->tex1.bytes.u--;
        prim->tex3.bytes.u--;
    }
    if (prim->xy0.parts.y > prim->xy3.parts.y) {
        prim->tex2.bytes.v--;
        prim->tex3.bytes.v--;
    }

    set_sprite_color_and_code(prim, scratch, render_state, record, pass);
}

static __inline__ void draw_sprite_parts_for_pass(SpriteLinkedScratch *scratch,
                                                  SpriteFrameState *render_state, s32 pass)
{
    SpritePartCommand *record;

    /* Callback entries have no texture, but can still end the list. */
    record = render_state->source;
    scratch->context_flags = render_state->flags;
    for (;; record++) {
        if (!(record->flags & SPRITE_PART_CALLBACK)) {
            SpriteQuadPacket *prim;

            /* Even a clipped part consumes a packet. */
            prim = scratch->packet_cursor;
            scratch->packet_cursor = prim + 1;

            build_sprite_vertices(scratch, record);
            project_sprite_quad(prim, scratch);

            if (sprite_has_visible_corner(prim)) {
                prim->tag.len = GPU_POLY_FT4_LENGTH;
                render_state->flags &= ~SPRITE_OFFSCREEN;
                fill_sprite_packet(prim, scratch, render_state, record, pass);
                AddPrim(scratch->ordering_table + scratch->ordering_depth, prim);
            }
        }

        /* SPRITE_PART_LAST is the sign bit of the flags byte. */
        if ((s8)record->flags < 0) {
            break;
        }
    }
}

/* Every image draws the same parts at its own screen origin. The original uses the projection matrix,
 * each copy one of the two other view matrices as its flag says. */
static __inline__ void draw_sprite_passes(SpriteLinkedScratch *scratch, SpriteFrameState *render_state)
{
    u16 base_x;
    s16 base_y;
    s32 pass_count = 1;
    s32 pass;

    PushMatrix();

    /* Remove the geometry offset here because projecting the corners adds it again. */
    scratch->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
    scratch->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;

    /* Keep the original position as the reference for every copy. */
    base_x = scratch->screen_origin.point.x;
    base_y = scratch->screen_origin.point.y;
    if (abs((s16)base_x) < COPY_RANGE && abs(base_y) < COPY_RANGE) {
        pass_count = 1 + DIMMED_COPIES;
    }

    for (pass = ORIGINAL_PASS; pass < pass_count; pass++) {
        if (pass != ORIGINAL_PASS) {
            /* All four copies share a fixed depth bucket. */
            scratch->ordering_depth = COPY_DEPTH;
            scratch->screen_origin.point.x = base_x - copy_displacement((s16)base_x, pass);
            scratch->screen_origin.point.y = base_y - copy_displacement(base_y, pass);
        }

        set_sprite_transform(scratch, render_state, pass);
        draw_sprite_parts_for_pass(scratch, render_state, pass);
    }

    PopMatrix();
}

/* Follow the draw chain even when a sprite fails the depth test. */
s32 draw_sprites_with_dimmed_copies(u8 *node_data, ObjectPosition *position, SpriteFrameState *render_state)
{
    GameWork *work = &g_game_work;
    SpriteLinkedScratch *scratch = LINKED_SPRITE_SCRATCH;
    GpuContext *draw_context = work->draw_buffer;

    /* Share the packet cursor and the scene ordering table across the chain. */
    scratch->packet_cursor = draw_context->packetCursor;
    scratch->ordering_table = &draw_context->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->work_matrix.t[2] = 0;

    for (;;) {
        ObjectNodeHeader *next_node;

        project_sprite_and_set_depths(scratch, position, render_state,
                                      &sprite_fixed_transform_matrix, &effect_view_matrix);

        /* The unsigned limit also rejects negative buckets. */
        if (scratch->ordering_depth < GPU_ORDER_DEPTH_LIMIT) {
            draw_sprite_passes(scratch, render_state);
        }

        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node == 0) {
            break;
        }

        node_data = NODE_BODY(next_node);
        position = next_node->position;
        render_state = next_node->sprite;
    }

    work->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}
