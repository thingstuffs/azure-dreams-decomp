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
s32 draw_linked_segment_aligned_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *sprite) {
    void *state = initial_state;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(state, position, sprite, sprite->depth_bias, 0);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            break;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
    return 0;
}

/* Process each linked state with draw_mesh_quads_with_orientation_mode in mode one. */
s32 draw_linked_oriented_mesh_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *sprite) {
    void *state = initial_state;
    ObjectNodeHeader *next_node;
    s32 mode = 1;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(state, position, sprite, sprite->depth_bias, mode);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            break;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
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
    s16 end_y;
    s16 end_x;
    s16 start_x;
    u16 second_coord;
    s32 start_depth;
    MATRIX *end_depth;
    s32 end_otz;
    s32 origin_x;
    s32 origin_y;
    u16 sprite_flags;
    s32 texture_override;
    s16 packet_code;
    u8 right_u;
    u8 bottom_v;
    TerrainQuadPacket *draw_packet;
    GpuContext *global_base;
    SpritePartCommand *part;
    GameWork *render_state;
    TerrainQuadPacket *packet_next;

    OrientedMeshScratch *scratch;
    scratch = (OrientedMeshScratch *)0x1F800000;
    global_base = g_game_work.draw_buffer;


    scratch->translate_z = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->ordering_table = &global_base->orderTag[GPU_ORDER_DEPTH_BASE];
    packet_next = global_base->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;
    scratch->endpoint.vx = endpoints->x.w.i;
    scratch->endpoint.vy = endpoints->y.w.i;
    render_state = &g_game_work;
    scratch->endpoint.vz = endpoints->z.w.i;
    /* The projector writes the two screen coordinates as one word. */
    start_depth = RotTransPers(&scratch->endpoint, &scratch->start_screen.word, &scratch->depth_cue, &scratch->gte_flag);
    scratch->sort_depth = start_depth;
    second_coord = endpoints->velocity_x.w.i;
    scratch->endpoint.vx = second_coord;
    second_coord = endpoints->velocity_y.w.i;
    scratch->endpoint.vy = second_coord;
    second_coord = endpoints->velocity_z.w.i;
    scratch->endpoint.vz = second_coord;
    end_otz = RotTransPers(&scratch->endpoint, &scratch->end_screen.word, &scratch->depth_cue, &scratch->gte_flag);
    end_y = scratch->end_screen.parts.y;
    packet_code = scratch->start_screen.parts.y;
    end_x = scratch->end_screen.parts.x;
    start_x = scratch->start_screen.parts.x;
    scratch->sort_depth = (scratch->sort_depth + end_otz) >> 1;
    scratch->segment_angle = ratan2(end_y - packet_code,
                                end_x - start_x);
    end_depth = &sprite_projection_matrix;
    mean_depth = scratch->sort_depth;
    end_depth->t[2] = mean_depth * 4;
    sort_depth = mean_depth - depth_bias;
    scratch->sort_depth = sort_depth;
    draw_mode = orient_mode;
    if ((u32) sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        s32 rotation_y;
        s32 scale_y;

        PushMatrix();
        scratch->start_screen.parts.x -= 0xA0;
        coord_end = scratch->start_screen.parts.y;
        scratch->start_screen.parts.y = coord_end - 0x78;
        scratch->end_screen.parts.x -= 0xA0;
        scratch->end_screen.parts.y -= 0x78;
        camera_rot_x = render_state->view.camera_rotation.parts.camera_rotation_x;
        camera_rot_z = render_state->view.camera_rotation.parts.camera_rotation_y;
        camera_rot_y = render_state->view.camera_rotation.parts.viewAngle;
        scratch->scale_x = camera_rot_x;
        scratch->scale_y = camera_rot_z;
        scratch->scale_z = camera_rot_y;
        scratch->rotation_x = sprite->angle_x;
        rotation_z = (sprite->angle_z - camera_rot_z) + render_state->view.view_rotation_offset.vz;
        if (orient_mode == 0) {
            rotation_z += scratch->segment_angle;
        }
        scratch->rotation_z = rotation_z;
        rotation_y = sprite->angle_y;
        scratch->rotation_y = ((scratch->scale_z + 0x100) & 0x1FF) + (rotation_y - 0x100);
        origin_x = sprite->offset_x;
        scratch->translate_x = origin_x;
        scratch->sprite_offset_x = origin_x;
        origin_y = sprite->offset_y;
        scratch->translate_y = origin_y;
        scratch->sprite_offset_y = origin_y;
        RotMatrix(&SPRITE_SCRATCH->angles, &SPRITE_SCRATCH->matrix_D0);
        scratch->scale_x = sprite->scale_x;
        scale_y = sprite->scale_y;
        scratch->scale_z = ONE;
        scratch->scale_y = scale_y;
        ScaleMatrix(&SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->input);
        CompMatrix(end_depth, &SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->matrix_50);
        SetTransMatrix(&SPRITE_SCRATCH->matrix_50);
        SetRotMatrix(&SPRITE_SCRATCH->matrix_50);
        part = sprite->source;
        scratch->sprite_flags = sprite->flags;
        for (;;) {
            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                s16 x_edge;
                s8 part_x;
                u16 x_adjust;
                s32 width;
                s16 y_edge;
                s8 part_y;
                u16 y_adjust;
                s32 height;

                scratch->texture_u = part->data.texture.u0;
                scratch->texture_v = part->data.texture.v0;
                scratch->texture_width = part->data.texture.width;
                scratch->texture_height = part->data.texture.height;
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                    part_x = part->offset_x;
                    x_adjust = scratch->sprite_offset_x;
                    width = (u16) scratch->texture_width;
                    x_edge = -part_x - x_adjust;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = x_edge;
                    x_edge -= width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = x_edge;
                } else {
                    part_x = part->offset_x;
                    x_adjust = scratch->sprite_offset_x;
                    width = (u16) scratch->texture_width;
                    x_edge = part_x - x_adjust;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = x_edge;
                    x_edge += width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = x_edge;
                }
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                    part_y = part->offset_y;
                    y_adjust = scratch->sprite_offset_y;
                    height = (u16) scratch->texture_height;
                    y_edge = -part_y - y_adjust;
                    scratch->vertices[1].vy = y_edge;
                    scratch->vertices[0].vy = y_edge;
                    y_edge -= height;
                    scratch->vertices[3].vy = y_edge;
                    scratch->vertices[2].vy = y_edge;
                } else {
                    part_y = part->offset_y;
                    y_adjust = scratch->sprite_offset_y;
                    height = (u16) scratch->texture_height;
                    y_edge = part_y - y_adjust;
                    scratch->vertices[1].vy = y_edge;
                    scratch->vertices[0].vy = y_edge;
                    y_edge += height;
                    scratch->vertices[3].vy = y_edge;
                    scratch->vertices[2].vy = y_edge;
                }
                RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                              &packet_next->xy0.word, &packet_next->xy1.word, &packet_next->xy2.word,
                              &packet_next->xy3.word, &scratch->depth_cue, &scratch->gte_flag);
                if (draw_mode != 0) {
                    if ((scratch->start_screen.parts.y << 0x10) < (scratch->end_screen.parts.y << 0x10)) {
                        packet_next->xy0.parts.x = packet_next->xy0.parts.x + scratch->start_screen.parts.x;
                        packet_next->xy1.parts.x = packet_next->xy1.parts.x + scratch->start_screen.parts.x;
                        packet_next->xy0.parts.y = packet_next->xy0.parts.y + scratch->start_screen.parts.y;
                        packet_next->xy1.parts.y = packet_next->xy1.parts.y + scratch->start_screen.parts.y;
                        packet_next->xy2.parts.x = packet_next->xy2.parts.x + scratch->end_screen.parts.x;
                        packet_next->xy3.parts.x = packet_next->xy3.parts.x + scratch->end_screen.parts.x;
                        packet_next->xy2.parts.y = packet_next->xy2.parts.y + scratch->end_screen.parts.y;
                        packet_next->xy3.parts.y = packet_next->xy3.parts.y + scratch->end_screen.parts.y;
                    } else {
                        packet_next->xy2.parts.x = packet_next->xy2.parts.x + scratch->start_screen.parts.x;
                        packet_next->xy3.parts.x = packet_next->xy3.parts.x + scratch->start_screen.parts.x;
                        packet_next->xy2.parts.y = packet_next->xy2.parts.y + scratch->start_screen.parts.y;
                        packet_next->xy3.parts.y = packet_next->xy3.parts.y + scratch->start_screen.parts.y;
                        packet_next->xy0.parts.x = packet_next->xy0.parts.x + scratch->end_screen.parts.x;
                        packet_next->xy1.parts.x = packet_next->xy1.parts.x + scratch->end_screen.parts.x;
                        packet_next->xy0.parts.y = packet_next->xy0.parts.y + scratch->end_screen.parts.y;
                        packet_next->xy1.parts.y = packet_next->xy1.parts.y + scratch->end_screen.parts.y;
                    }
                } else {
                    packet_next->xy2.parts.x = packet_next->xy2.parts.x + scratch->start_screen.parts.x;
                    packet_next->xy2.parts.y = packet_next->xy2.parts.y + scratch->start_screen.parts.y;
                    packet_next->xy1.parts.x = packet_next->xy1.parts.x + scratch->end_screen.parts.x;
                    packet_next->xy1.parts.y = packet_next->xy1.parts.y + scratch->end_screen.parts.y;
                    packet_next->xy0.parts.x = packet_next->xy0.parts.x + scratch->start_screen.parts.x;
                    packet_next->xy0.parts.y = packet_next->xy0.parts.y + scratch->start_screen.parts.y;
                    packet_next->xy3.parts.x = packet_next->xy3.parts.x + scratch->end_screen.parts.x;
                    packet_next->xy3.parts.y = packet_next->xy3.parts.y + scratch->end_screen.parts.y;
                }
                visible_a = 0;
                if ((u32) ((packet_next->xy0.parts.x + 0x20) & 0xFFFF) < 0x181U) {
                    coord_work = (packet_next->xy0.parts.y + 0x20) & 0xFFFF;
                    visible_a = (u32) coord_work < 0x121U;
                }
                visible_b = 0;
                if ((u32) ((packet_next->xy1.parts.x + 0x20) & 0xFFFF) < 0x181U) {
                    coord_work = (packet_next->xy1.parts.y + 0x20) & 0xFFFF;
                    visible_b = (u32) coord_work < 0x121U;
                }
                visible_c = 0;
                visible_ab = visible_a | visible_b;
                if ((u32) ((packet_next->xy2.parts.x + 0x20) & 0xFFFF) < 0x181U) {
                    coord_work = (packet_next->xy2.parts.y + 0x20) & 0xFFFF;
                    visible_c = (u32) coord_work < 0x121U;
                }
                visible_d = 0;
                visible_abc = visible_ab | visible_c;
                if ((u32) ((packet_next->xy3.parts.x + 0x20) & 0xFFFF) < 0x181U) {
                    coord_work = (packet_next->xy3.parts.y + 0x20) & 0xFFFF;
                    visible_d = (u32) coord_work < 0x121U;
                }
                coord_work = visible_abc | visible_d;
                if (coord_work != 0) {
                    s32 u_end;
                    s32 v_end;
                    s32 left_x;
                    s32 packed_uv;
                    s32 right_uv;

                    setlen(packet_next, GPU_POLY_FT4_LENGTH);
                    sprite->flags &= ~SPRITE_OFFSCREEN;
                    coord_work = scratch->texture_width;
                    coord_end = scratch->texture_u;
                    coord_work -= 1;
                    u_end = coord_work + coord_end;
                    coord_end = u_end;
                    scratch->texture_width = coord_end;
                    if (coord_end & 0x100) {
                        coord_work = coord_end - 1;
                        scratch->texture_width = coord_work;
                    }
                    coord_work = scratch->texture_height;
                    coord_end = scratch->texture_v;
                    coord_work -= 1;
                    v_end = coord_work + coord_end;
                    coord_end = v_end;
                    scratch->texture_height = coord_end;
                    if (coord_end & 0x100) {
                        coord_work = coord_end - 1;
                        scratch->texture_height = coord_work;
                    }
                    scratch->texture_height <<= 8;
                    scratch->texture_v <<= 8;
                    texture_override = sprite->clut;
                    if (texture_override != 0) {
                        if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                            packet_next->uv0.halves.attr = texture_override;
                        } else {
                            s32 texture_sum;

                            coord_work = part->clut;
                            texture_sum = texture_override + coord_work;
                            coord_work = texture_sum;
                            packet_next->uv0.halves.attr = coord_work;
                        }
                    } else {
                        coord_work = part->clut;
                        packet_next->uv0.halves.attr = coord_work;
                    }
                    packet_next->uv0.halves.uv = scratch->texture_v + scratch->texture_u;
                    packet_next->uv1.halves.uv = scratch->texture_v + scratch->texture_width;
                    texture_override = sprite->tpage_abr;
                    if (texture_override != 0) {
                        s32 texture_sum;

                        coord_work = part->tpage;
                        coord_work &= ~BLEND_MASK;
                        texture_sum = texture_override + coord_work;
                        coord_work = texture_sum;
                    } else {
                        coord_work = part->tpage;
                    }
                    packet_next->uv1.halves.attr = coord_work;
                    packet_next->uv2.halves.uv = scratch->texture_height | scratch->texture_u;
                    left_x = (s16)packet_next->xy0.parts.x;
                    packed_uv = (u16) scratch->texture_height;
                    right_uv = (u16) scratch->texture_width;
                    packed_uv |= right_uv;
                    packet_next->uv3.halves.uv = packed_uv;
                    if ((s16)packet_next->xy3.parts.x < left_x) {
                        right_u = packet_next->uv3.bytes.u; packet_next->uv3.bytes.u += 0xFF;
                        packet_next->uv1.bytes.u = right_u;
                    }
                    if ((s16)packet_next->xy0.parts.y > (s16)packet_next->xy3.parts.y) {
                        bottom_v = packet_next->uv3.bytes.v; packet_next->uv3.bytes.v += 0xFF;
                        packet_next->uv2.bytes.v = bottom_v;
                    }
                    packet_code = part->code;
                    sprite->color.c.code = packet_code;
                    sprite_flags = scratch->sprite_flags;
                    if (sprite_flags & SPRITE_SET_SEMI_TRANS) {
                        if (sprite_flags & SPRITE_SEMI_TRANS) {
                            coord_work = packet_code | GPU_CODE_SEMI_TRANS;
                        } else {
                            coord_work = packet_code & (0xFF & ~GPU_CODE_SEMI_TRANS);
                        }
                        sprite->color.c.code = coord_work;
                    }
                    draw_packet = packet_next;
                    __builtin_memcpy(&packet_next->color.word, &sprite->color.word, sizeof(sprite->color.word));
                    packet_next++;
                    AddPrim(scratch->ordering_table + scratch->sort_depth, draw_packet);
                }
            }
            if ((s8) part->flags < 0) {
                break;
            }
            part++;
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet_next;
}
