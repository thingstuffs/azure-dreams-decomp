#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
/* Draws linked mesh quads using the selected orientation mode. */
#include "dungeon/effect/oriented_mesh_quads_g00367.h"
#include "shared/game_work.h"
#include "dungeon/effect.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics/sprite_visibility.h"
#include "shared/direction.h"
#include "engine/graphics/sprite_packet.h"

enum {
    MESH_ALIGN_TO_SEGMENT = 0,
    MESH_ALIGN_BY_SCREEN_Y = 1
};

/* Anchor the columns of each linked quad to the segment endpoints. */
s32 draw_linked_segment_aligned_quads(void *first_body, struct ObjectPosition *position, SpriteFrameState *sprite) {
    void *body = first_body;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(body, position, sprite, sprite->depth_bias, MESH_ALIGN_TO_SEGMENT);
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == 0) {
            break;
        }
        body = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
    return 0;
}

/* Anchor the rows of each linked quad in screen Y order. */
s32 draw_linked_oriented_mesh_quads(void *first_body, struct ObjectPosition *position, SpriteFrameState *sprite) {
    void *body = first_body;
    ObjectNodeHeader *next_node;
    s32 mode = MESH_ALIGN_BY_SCREEN_Y;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(body, position, sprite, sprite->depth_bias, mode);
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == 0) {
            break;
        }
        body = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
    return 0;
}

enum { MESH_HALF_STEP = ANGLE_STEP / 2 };

static __inline__ s32 project_mesh_endpoint(OrientedMeshScratch *scratch, PackedScreenPoint *screen,
                                            const Fixed1616 *x, const Fixed1616 *y, const Fixed1616 *z)
{
    scratch->endpoint.vx = x->w.i;
    scratch->endpoint.vy = y->w.i;
    scratch->endpoint.vz = z->w.i;
    return RotTransPers(&scratch->endpoint, &screen->word, &scratch->depth_cue, &scratch->gte_flag);
}

static __inline__ void project_mesh_segment(OrientedMeshScratch *scratch, const ObjectPosition *endpoints,
                                            s16 depth_bias)
{
    s32 end_depth;

    /* These effects store the second point in the velocity fields. */
    scratch->sort_depth = project_mesh_endpoint(scratch, &scratch->start,
                                                &endpoints->x, &endpoints->y, &endpoints->z);
    end_depth = project_mesh_endpoint(scratch, &scratch->end,
                                      &endpoints->velocity_x, &endpoints->velocity_y, &endpoints->velocity_z);

    /* RotTransPers returns Z divided by four. Apply the bias only to the bucket. */
    scratch->sort_depth = (scratch->sort_depth + end_depth) >> 1;
    scratch->segment_angle = ratan2(scratch->end.parts.y - scratch->start.parts.y,
                                    scratch->end.parts.x - scratch->start.parts.x);
    sprite_projection_matrix.t[2] = scratch->sort_depth * SPRITE_Z_PER_OTZ;
    scratch->sort_depth -= depth_bias;
}

static __inline__ void set_mesh_transform(OrientedMeshScratch *scratch, const SpriteFrameState *sprite,
                                          const GameWork *work, s16 orient_mode)
{
    s32 rotation_z;

    /* The GTE adds this offset again when it projects the corners. */
    scratch->start.parts.x -= SPRITE_GEOM_OFFSET_X;
    scratch->end.parts.x -= SPRITE_GEOM_OFFSET_X;
    scratch->start.parts.y -= SPRITE_GEOM_OFFSET_Y;
    scratch->end.parts.y -= SPRITE_GEOM_OFFSET_Y;

    /* ScaleMatrix reuses these camera slots once the rotation is built. */
    scratch->input.vx = work->view.camera_rotation.parts.camera_rotation_x;
    scratch->input.vy = work->view.camera_rotation.parts.camera_rotation_y;
    scratch->input.vz = work->view.camera_rotation.parts.viewAngle;

    scratch->angles.vx = sprite->angle_x;
    rotation_z = (sprite->angle_z - scratch->input.vy) + work->view.view_rotation_offset.vz;
    if (orient_mode == MESH_ALIGN_TO_SEGMENT) {
        rotation_z += scratch->segment_angle;
    }
    scratch->angles.vz = rotation_z;

    /* Add the view angle's deviation from the nearest of eight directions. */
    scratch->angles.vy = ((scratch->input.vz + MESH_HALF_STEP) & (ANGLE_STEP - 1))
                       - MESH_HALF_STEP + sprite->angle_y;

    /* Translate back by the pivot subtracted in build_mesh_vertices. */
    scratch->sprite_offset_x = scratch->local_matrix.t[0] = sprite->offset_x;
    scratch->sprite_offset_y = scratch->local_matrix.t[1] = sprite->offset_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);

    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = ONE;
    ScaleMatrix(&scratch->local_matrix, &scratch->input);

    CompMatrix(&sprite_projection_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);
}

static __inline__ void set_mesh_columns(OrientedMeshScratch *scratch, s16 first, s16 second)
{
    scratch->vertices[0].vx = scratch->vertices[2].vx = first;
    scratch->vertices[1].vx = scratch->vertices[3].vx = second;
}

static __inline__ void set_mesh_rows(OrientedMeshScratch *scratch, s16 first, s16 second)
{
    scratch->vertices[0].vy = scratch->vertices[1].vy = first;
    scratch->vertices[2].vy = scratch->vertices[3].vy = second;
}

static __inline__ void build_mesh_vertices(OrientedMeshScratch *scratch, const SpritePartCommand *part)
{
    s16 x_edge;
    s16 y_edge;

    scratch->uv_u_start = part->data.texture.u0;
    scratch->uv_v_start = part->data.texture.v0;
    scratch->uv_u_extent = part->data.texture.width;
    scratch->uv_v_extent = part->data.texture.height;

    /* A part flip and a sprite flip on the same axis cancel. */
    if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
        x_edge = -part->offset_x - scratch->sprite_offset_x;
        set_mesh_columns(scratch, x_edge, x_edge - scratch->uv_u_extent);
    } else {
        x_edge = part->offset_x - scratch->sprite_offset_x;
        set_mesh_columns(scratch, x_edge, x_edge + scratch->uv_u_extent);
    }

    if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
        y_edge = -part->offset_y - scratch->sprite_offset_y;
        set_mesh_rows(scratch, y_edge, y_edge - scratch->uv_v_extent);
    } else {
        y_edge = part->offset_y - scratch->sprite_offset_y;
        set_mesh_rows(scratch, y_edge, y_edge + scratch->uv_v_extent);
    }
}

static __inline__ void offset_mesh_rows(SpriteQuadPacket *quad, const OrientedMeshScratch *scratch)
{
    /* Corners 0 and 1 follow the smaller screen Y. The end wins a tie. */
    if (scratch->start.parts.y < scratch->end.parts.y) {
        quad->xy0.parts.x += scratch->start.parts.x;
        quad->xy1.parts.x += scratch->start.parts.x;
        quad->xy0.parts.y += scratch->start.parts.y;
        quad->xy1.parts.y += scratch->start.parts.y;
        quad->xy2.parts.x += scratch->end.parts.x;
        quad->xy3.parts.x += scratch->end.parts.x;
        quad->xy2.parts.y += scratch->end.parts.y;
        quad->xy3.parts.y += scratch->end.parts.y;
    } else {
        quad->xy2.parts.x += scratch->start.parts.x;
        quad->xy3.parts.x += scratch->start.parts.x;
        quad->xy2.parts.y += scratch->start.parts.y;
        quad->xy3.parts.y += scratch->start.parts.y;
        quad->xy0.parts.x += scratch->end.parts.x;
        quad->xy1.parts.x += scratch->end.parts.x;
        quad->xy0.parts.y += scratch->end.parts.y;
        quad->xy1.parts.y += scratch->end.parts.y;
    }
}

static __inline__ void offset_mesh_columns(SpriteQuadPacket *quad, const OrientedMeshScratch *scratch)
{
    /* Anchor corners 0 and 2 at the start, 1 and 3 at the end. */
    quad->xy2.parts.x += scratch->start.parts.x;
    quad->xy2.parts.y += scratch->start.parts.y;
    quad->xy1.parts.x += scratch->end.parts.x;
    quad->xy1.parts.y += scratch->end.parts.y;
    quad->xy0.parts.x += scratch->start.parts.x;
    quad->xy0.parts.y += scratch->start.parts.y;
    quad->xy3.parts.x += scratch->end.parts.x;
    quad->xy3.parts.y += scratch->end.parts.y;
}

static __inline__ void project_mesh_quad(SpriteQuadPacket *quad, OrientedMeshScratch *scratch,
                                         s16 orient_mode)
{
    RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                  &scratch->vertices[2], &scratch->vertices[3],
                  &quad->xy0.word, &quad->xy1.word, &quad->xy2.word, &quad->xy3.word,
                  &scratch->depth_cue, &scratch->gte_flag);

    if (orient_mode != MESH_ALIGN_TO_SEGMENT) {
        offset_mesh_rows(quad, scratch);
    } else {
        offset_mesh_columns(quad, scratch);
    }
}

static __inline__ void fill_mesh_packet(SpriteQuadPacket *quad, OrientedMeshScratch *scratch,
                                        SpriteFrameState *sprite, const SpritePartCommand *part)
{
    /* Reuse the size slots for inclusive ends. A final U of 256 adds one to V at corner 1
     * and sets the low bit of V at corner 3. */
    mesh_extent_to_last_texel(&scratch->uv_u_extent, scratch->uv_u_start);
    mesh_extent_to_last_texel(&scratch->uv_v_extent, scratch->uv_v_start);
    scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
    scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;

    /* A nonzero sprite palette replaces or offsets the part palette. */
    if (sprite->clut != 0) {
        if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
            quad->tex0.halves.attr = sprite->clut;
        } else {
            quad->tex0.halves.attr = sprite->clut + part->clut;
        }
    } else {
        quad->tex0.halves.attr = part->clut;
    }
    quad->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
    quad->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;

    /* Keep the part page, with the sprite blend setting if present. */
    if (sprite->tpage_abr != 0) {
        quad->tex1.halves.attr = sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
    } else {
        quad->tex1.halves.attr = part->tpage;
    }
    quad->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
    quad->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;

    /* On a reversed axis only corner 3 steps back. Its neighbour gets the old byte. */
    if (quad->xy0.parts.x > quad->xy3.parts.x) {
        quad->tex1.bytes.u = quad->tex3.bytes.u--;
    }
    if (quad->xy0.parts.y > quad->xy3.parts.y) {
        quad->tex2.bytes.v = quad->tex3.bytes.v--;
    }

    /* Apply any sprite transparency override to this part's GPU command. */
    sprite->color.c.code = part->code;
    if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
        if (scratch->sprite_flags & SPRITE_SEMI_TRANS) {
            sprite->color.c.code |= GPU_CODE_SEMI_TRANS;
        } else {
            sprite->color.c.code &= ~GPU_CODE_SEMI_TRANS;
        }
    }

    quad->color.word = sprite->color.word;
}

/* Stretch a sprite between two projected points, anchoring columns along the segment
 * or rows in screen Y order. */
void draw_mesh_quads_with_orientation_mode(void *unused, ObjectPosition *endpoints, SpriteFrameState *sprite,
                                           s16 depth_bias, s16 orient_mode)
{
    GameWork *work = &g_game_work;
    GpuContext *draw_context = work->draw_buffer;
    SpriteQuadPacket *packet_next;
    OrientedMeshScratch *scratch = (OrientedMeshScratch *)0x1F800000;

    /* All parts lie in one plane and share a depth bucket. */
    scratch->local_matrix.t[2] = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz =
        scratch->vertices[2].vz = scratch->vertices[3].vz = 0;
    scratch->ordering_table = &draw_context->orderTag[GPU_ORDER_DEPTH_BASE];
    packet_next = draw_context->packetCursor;

    /* Keep the sprite off screen until the first visible part. */
    sprite->flags |= SPRITE_OFFSCREEN;
    project_mesh_segment(scratch, endpoints, depth_bias);

    /* The unsigned limit rejects negative buckets too. */
    if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        SpritePartCommand *part;

        PushMatrix();
        set_mesh_transform(scratch, sprite, work, orient_mode);

        part = sprite->source;
        scratch->sprite_flags = sprite->flags;

        for (;; part++) {
            /* Callback commands have no texture data. */
            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                build_mesh_vertices(scratch, part);
                project_mesh_quad(packet_next, scratch, orient_mode);

                if (sprite_has_visible_corner(packet_next)) {
                    packet_next->tag.len = GPU_POLY_FT4_LENGTH;
                    sprite->flags &= ~SPRITE_OFFSCREEN;
                    fill_mesh_packet(packet_next, scratch, sprite, part);

                    /* Only queued quads consume space in the draw buffer. */
                    AddPrim(scratch->ordering_table + scratch->sort_depth, packet_next);
                    packet_next++;
                }
            }

            /* SPRITE_PART_LAST is the sign bit, even for a skipped callback. */
            if ((s8)part->flags < 0) {
                break;
            }
        }

        PopMatrix();
    }

    work->draw_buffer->packetCursor = packet_next;
}
