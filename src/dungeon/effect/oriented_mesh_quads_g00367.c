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

/* Process each linked state with draw_mesh_quads_with_orientation_mode in mode zero. */
s32 draw_linked_segment_aligned_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *data) {
    void *state = initial_state;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(state, position, data, data->depth_bias, 0);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            break;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        data = next_node->sprite;
    }
    return 0;
}

/* Process each linked state with draw_mesh_quads_with_orientation_mode in mode one. */
s32 draw_linked_oriented_mesh_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *data) {
    void *state = initial_state;
    ObjectNodeHeader *next_node;
    s32 mode = 1;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(state, position, data, data->depth_bias, mode);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            break;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        data = next_node->sprite;
    }
    return 0;
}

/* Projects sprite parts between two endpoints and queues visible textured quads. */
void draw_mesh_quads_with_orientation_mode(void *unused, ObjectPosition *endpoints, SpriteFrameState *sprite, s16 depth_bias, s16 orient_mode) {
    s32 camera_rot_x;
    s32 camera_rot_z;
    s32 camera_rot_y;
    s32 rotation_z;
    s32 visible_abc;
    s32 visible_ab;
    s16 draw_mode;
    s32 mean_depth;
    s32 sort_depth;
    s32 coord_work;
    s32 coord_end;
    s32 visible_c;
    s32 visible_a;
    s32 visible_b;
    s32 visible_d;
    u16 end_y;
    u16 end_x;
    u16 start_x;
    u16 second_coord;
    s32 start_depth;
    MATRIX *end_depth;
    s32 otz2;
    s32 origin_x;
    s32 origin_y;
    u16 sprite_flags;
    u16 segment_angle;
    s32 texture_override;
    u16 packet_code;
    u8 right_u;
    u8 bottom_v;
    POLY_FT4 *draw_packet;
    GpuContext *global_base;
    SpritePartCommand *part;
    GameWork *render_state;
    POLY_FT4 *packet_next;

    OrientedMeshScratch *scratch;
    scratch = (OrientedMeshScratch *)0x1F800000;
    global_base = g_game_work.draw_buffer;


    scratch->translate_z = 0;
    scratch->unk_08C = 0;
    scratch->unk_084 = 0;
    scratch->unk_07C = 0;
    scratch->unk_074 = 0;
    scratch->ordering_table = &global_base->orderTag[GPU_ORDER_DEPTH_BASE];
    packet_next = global_base->packetCursor;
    sprite->flags = (u16) (sprite->flags | 0x8000);
    scratch->endpoint_x = (u16) endpoints->x.w.i;
    scratch->endpoint_y = (u16) endpoints->y.w.i;
    render_state = &g_game_work;
    scratch->endpoint_z = (u16) endpoints->z.w.i;
    /* The projector writes the two screen coordinates as one word. */
    start_depth = RotTransPers(scratch, (s32 *)&scratch->start_screen_x, &scratch->depth_cue, &scratch->gte_flag);
    scratch->sort_depth = start_depth;
    second_coord = endpoints->velocity_x.w.i;
    scratch->endpoint_x = second_coord;
    second_coord = endpoints->velocity_y.w.i;
    scratch->endpoint_y = second_coord;
    second_coord = endpoints->velocity_z.w.i;
    scratch->endpoint_z = second_coord;
    otz2 = RotTransPers(scratch, (s32 *)&scratch->end_screen_x, &scratch->depth_cue, &scratch->gte_flag);
    end_y = scratch->end_screen_y;
    packet_code = scratch->start_screen_y;
    end_x = scratch->end_screen_x;
    start_x = scratch->start_screen_x;
    scratch->sort_depth = (s32)(scratch->sort_depth + otz2) >> 1;
    scratch->segment_angle = ratan2((s16)end_y - (s16)packet_code,
                                (s16)end_x - (s16)start_x);
    end_depth = &sprite_projection_matrix;
    mean_depth = scratch->sort_depth;
    end_depth->t[2] = (s32) (mean_depth * 4);
    sort_depth = mean_depth - depth_bias;
    scratch->sort_depth = sort_depth;
    draw_mode = orient_mode;
    if ((u32) sort_depth < 0x1E0U) {
        PushMatrix();
        scratch->start_screen_x -= 0xA0;
        coord_end = scratch->start_screen_y;
        scratch->start_screen_y = coord_end - 0x78;
        scratch->end_screen_x -= 0xA0;
        scratch->end_screen_y -= 0x78;
        camera_rot_x = render_state->view.camera_rotation.parts.camera_rotation_x;
        camera_rot_z = render_state->view.camera_rotation.parts.camera_rotation_y;
        camera_rot_y = render_state->view.camera_rotation.parts.viewAngle;
        scratch->scale_x = camera_rot_x;
        scratch->scale_y = camera_rot_z;
        scratch->scale_z = camera_rot_y;
        scratch->rotation_x = (u16) sprite->angle_x;
        rotation_z = (sprite->angle_z - camera_rot_z) + render_state->view.view_rotation_offset.view_rotation_offset_z;
        if (orient_mode == 0) {
            segment_angle = scratch->segment_angle;
            rotation_z += (s16)segment_angle;
        }
        {
            s32 rotation_y;
            scratch->rotation_z = rotation_z;
            rotation_y = sprite->angle_y;
            scratch->rotation_y = (s16) ((((u16) scratch->scale_z + 0x100) & 0x1FF) + (s16) (rotation_y - 0x100));
            origin_x = sprite->offset_x;
            scratch->translate_x = (s32) origin_x;
            scratch->sprite_offset_x = origin_x;
            origin_y = sprite->offset_y;
            scratch->translate_y = (s32) origin_y;
            scratch->sprite_offset_y = origin_y;
            RotMatrix(&SPRITE_SCRATCH->angles, &SPRITE_SCRATCH->matrix_D0);
        }
        {
            s32 scale_x;
            s32 scale_y;
            s32 scale_z;
            scale_x = sprite->scale_x;
            scratch->scale_x = scale_x;
            scale_y = sprite->scale_y;
            scale_z = 0x1000;
            scratch->scale_z = scale_z;
            scratch->scale_y = scale_y;
            ScaleMatrix(&SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->input);
        }
        CompMatrix(end_depth, &SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->matrix_50);
        SetTransMatrix(&SPRITE_SCRATCH->matrix_50);
        SetRotMatrix(&SPRITE_SCRATCH->matrix_50);
        part = sprite->source;
        scratch->sprite_flags = (u16) sprite->flags;
        for (;;) {
        if (!(part->flags & 0x20)) {
            scratch->texture_u = (s32) part->data.texture.u0;
            scratch->texture_v = (s32) part->data.texture.v0;
            scratch->texture_width = (s32) part->data.texture.width;
            scratch->texture_height = (s32) part->data.texture.height;
            {
                s16 edge_coord;
                s8 part_coord;
                u16 axis_adjust;
                s32 axis_extent;
                if ((part->flags ^ scratch->sprite_flags) & 1) {
                    part_coord = part->offset_x;
                    axis_adjust = scratch->sprite_offset_x;
                    axis_extent = (u16) scratch->texture_width;
                    edge_coord = -part_coord - axis_adjust;
                    scratch->unk_080 = edge_coord;
                    scratch->unk_070 = edge_coord;
                    edge_coord -= axis_extent;
                    scratch->unk_088 = edge_coord;
                    scratch->unk_078 = edge_coord;
                } else {
                    part_coord = part->offset_x;
                    axis_adjust = scratch->sprite_offset_x;
                    axis_extent = (u16) scratch->texture_width;
                    edge_coord = part_coord - axis_adjust;
                    scratch->unk_080 = edge_coord;
                    scratch->unk_070 = edge_coord;
                    edge_coord += axis_extent;
                    scratch->unk_088 = edge_coord;
                    scratch->unk_078 = edge_coord;
                }
            }
            {
                s16 edge_coord;
                s8 part_coord;
                u16 axis_adjust;
                s32 axis_extent;
                if ((part->flags ^ scratch->sprite_flags) & 2) {
                    part_coord = part->offset_y;
                    axis_adjust = scratch->sprite_offset_y;
                    axis_extent = (u16) scratch->texture_height;
                    edge_coord = -part_coord - axis_adjust;
                    scratch->unk_07A = edge_coord;
                    scratch->unk_072 = edge_coord;
                    edge_coord -= axis_extent;
                    scratch->unk_08A = edge_coord;
                    scratch->unk_082 = edge_coord;
                } else {
                    part_coord = part->offset_y;
                    axis_adjust = scratch->sprite_offset_y;
                    axis_extent = (u16) scratch->texture_height;
                    edge_coord = part_coord - axis_adjust;
                    scratch->unk_07A = edge_coord;
                    scratch->unk_072 = edge_coord;
                    edge_coord += axis_extent;
                    scratch->unk_08A = edge_coord;
                    scratch->unk_082 = edge_coord;
                }
            }
            RotTransPers4(&scratch->unk_070, &scratch->unk_078, &scratch->unk_080, &scratch->unk_088,
                          &packet_next->x0, &packet_next->x1, &packet_next->x2,
                          &packet_next->x3, &scratch->depth_cue, &scratch->gte_flag);
            if (draw_mode != 0) {
                if ((scratch->start_screen_y << 0x10) < (scratch->end_screen_y << 0x10)) {
                    packet_next->x0 = packet_next->x0 + scratch->start_screen_x;
                    packet_next->x1 = (packet_next->x1 + scratch->start_screen_x);
                    packet_next->y0 = (packet_next->y0 + scratch->start_screen_y);
                    packet_next->y1 = (packet_next->y1 + scratch->start_screen_y);
                    packet_next->x2 = (packet_next->x2 + scratch->end_screen_x);
                    packet_next->x3 = packet_next->x3 + scratch->end_screen_x;
                    packet_next->y2 = (packet_next->y2 + scratch->end_screen_y);
                    packet_next->y3 = (packet_next->y3 + scratch->end_screen_y);
                } else {
                    packet_next->x2 = (packet_next->x2 + scratch->start_screen_x);
                    packet_next->x3 = packet_next->x3 + scratch->start_screen_x;
                    packet_next->y2 = (packet_next->y2 + scratch->start_screen_y);
                    packet_next->y3 = (packet_next->y3 + scratch->start_screen_y);
                    packet_next->x0 = packet_next->x0 + scratch->end_screen_x;
                    packet_next->x1 = (packet_next->x1 + scratch->end_screen_x);
                    packet_next->y0 = (packet_next->y0 + scratch->end_screen_y);
                    packet_next->y1 = (packet_next->y1 + scratch->end_screen_y);
                }
            } else {
                packet_next->x2 = (packet_next->x2 + scratch->start_screen_x);
                packet_next->y2 = (packet_next->y2 + scratch->start_screen_y);
                packet_next->x1 = (packet_next->x1 + scratch->end_screen_x);
                packet_next->y1 = (packet_next->y1 + scratch->end_screen_y);
                packet_next->x0 = packet_next->x0 + scratch->start_screen_x;
                packet_next->y0 = (packet_next->y0 + scratch->start_screen_y);
                packet_next->x3 = packet_next->x3 + scratch->end_screen_x;
                packet_next->y3 = (packet_next->y3 + scratch->end_screen_y);
            }
            visible_a = 0;
            if ((u32) (((u16)packet_next->x0 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = ((u16)packet_next->y0 + 0x20) & 0xFFFF;
                visible_a = (u32) coord_work < 0x121U;
            }
            visible_b = 0;
            if ((u32) (((u16)packet_next->x1 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = ((u16)packet_next->y1 + 0x20) & 0xFFFF;
                visible_b = (u32) coord_work < 0x121U;
            }
            visible_c = 0;
            visible_ab = visible_a | visible_b;
            if ((u32) (((u16)packet_next->x2 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = ((u16)packet_next->y2 + 0x20) & 0xFFFF;
                visible_c = (u32) coord_work < 0x121U;
            }
            visible_d = 0;
            visible_abc = visible_ab | visible_c;
            if ((u32) (((u16)packet_next->x3 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = ((u16)packet_next->y3 + 0x20) & 0xFFFF;
                visible_d = (u32) coord_work < 0x121U;
            }
            coord_work = visible_abc | visible_d;
            if (coord_work != 0) {
                ((GpuLinkTag *)&packet_next->tag)->len = 9;
                sprite->flags = (u16) (sprite->flags & 0x7FFF);
                coord_work = scratch->texture_width;
                coord_end = scratch->texture_u;
                coord_work -= 1;
                {
                    s32 total_coord = coord_work + coord_end;
                    coord_end = total_coord;
                }
                scratch->texture_width = coord_end;
                if (coord_end & 0x100) {
                    coord_work = coord_end - 1;
                    scratch->texture_width = coord_work;
                }
                coord_work = scratch->texture_height;
                coord_end = scratch->texture_v;
                coord_work -= 1;
                {
                    s32 total_coord = coord_work + coord_end;
                    coord_end = total_coord;
                }
                scratch->texture_height = coord_end;
                if (coord_end & 0x100) {
                    coord_work = coord_end - 1;
                    scratch->texture_height = coord_work;
                }
                scratch->texture_height <<= 8;
                scratch->texture_v <<= 8;
                texture_override = sprite->clut;
                if (texture_override != 0) {
                    if (scratch->sprite_flags & 0x100) {
                        packet_next->clut = texture_override;
                    } else {
                        coord_work = part->clut;
                        {
                            s32 texture_sum = texture_override + coord_work;
                            coord_work = texture_sum;
                        }
                        packet_next->clut = coord_work;
                    }
                } else {
                    coord_work = (u16) part->clut;
                    packet_next->clut = coord_work;
                }
                /* BYTES: the texture coordinates are stored in pairs. */
                *(s16 *)&packet_next->u0 = (s16) ((u16) scratch->texture_v + (u16) scratch->texture_u);
                *(s16 *)&packet_next->u1 = (s16) ((u16) scratch->texture_v + (u16) scratch->texture_width);
                texture_override = sprite->tpage_abr;
                if (texture_override != 0) {
                    coord_work = part->tpage;
                    coord_work &= 0xFF9F;
                    {
                        s32 texture_sum = texture_override + coord_work;
                        coord_work = texture_sum;
                    }
                } else {
                    coord_work = (u16) part->tpage;
                }
                packet_next->tpage = coord_work;
                {
                    s32 left_x;
                    s32 packed_uv;
                    s32 right_uv;
                    *(s16 *)&packet_next->u2 = (s16) (scratch->texture_height | scratch->texture_u);
                    left_x = packet_next->x0;
                    packed_uv = (u16) scratch->texture_height;
                    right_uv = (u16) scratch->texture_width;
                    packed_uv |= right_uv;
                    *(s16 *)&packet_next->u3 = (s16) packed_uv;
                    if (packet_next->x3 < left_x) {
                        right_u = packet_next->u3;
                        packet_next->u3 = (u8) (right_u + 0xFF);
                        packet_next->u1 = right_u;
                    }
                }
                if (packet_next->y0 > packet_next->y3) {
                    bottom_v = packet_next->v3;
                    packet_next->v3 = (u8) (bottom_v + 0xFF);
                    packet_next->v2 = bottom_v;
                }
                packet_code = part->code;
                sprite->color.c.code = packet_code;
                sprite_flags = scratch->sprite_flags;
                if (sprite_flags & 8) {
                    if (sprite_flags & 4) {
                        coord_work = packet_code | 2;
                    } else {
                        coord_work = packet_code & 0xFD;
                    }
                    sprite->color.c.code = coord_work;
                }
                draw_packet = packet_next;
                __builtin_memcpy(&packet_next->r0, &sprite->color.word, sizeof(sprite->color.word));
                packet_next = packet_next + 1;
                AddPrim(scratch->ordering_table + scratch->sort_depth, draw_packet);
            }
        }
        if ((s8) part->flags < 0) {
            break;
        }
        part = part + 1;
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet_next;
}
