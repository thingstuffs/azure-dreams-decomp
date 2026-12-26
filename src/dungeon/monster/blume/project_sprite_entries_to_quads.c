#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "dungeon/monster/blume/project_sprite_entries_to_quads.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/monster/blume.h"
#include "dungeon/monster/blume/fading_motion.h"
#include "dungeon/effect/shaded_quad_scratch.h"


/*
 * Projects flipped sprite quads with depth and screen checks, dispatches custom drawing entries,
 * and queues packets. The spell attaches the sprite commands to this same
 * fading body. The motion callback shrinks its width and increases its height.
 */
void project_sprite_entries_to_quads(BlumeFadingMotionBody *effect, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias) {
    s32 screen_y3;
    s32 view_rot_z;
    s32 view_rot_x;
    s32 view_rot_y;
    s16 top_y;
    s16 bottom_y;
    s16 flipped_left_x;
    s16 left_x;
    s16 right_x;
    s16 flipped_top_y;
    s32 first_three_visible;
    s32 first_two_visible;
    s32 corner2_visible;
    s32 corner0_visible;
    s32 corner1_visible;
    s32 corner3_visible;
    u32 view_y_angle;
    u16 field_value;
    u32 depth;
    u32 ot_index;
    u32 depth_scaled;
    u32 coord_offset;
    GpuContext *state;
    s16 screen_y;
    u32 coord_value;
    SpritePartCallback draw_callback;
    SpritePartCommand *render_data;
    GameWork *render_state;
    SpriteQuadPacket *packet;
    ShadedQuadScratch *scratch_page;
    scratch_page = SHADED_QUAD_SCRATCH;

    state = g_game_work.draw_buffer;
    scratch_page->local_matrix.t[2] = 0;
    scratch_page->vertices[3].vz = 0;
    scratch_page->vertices[2].vz = 0;
    scratch_page->vertices[1].vz = 0;
    scratch_page->vertices[0].vz = 0;
    scratch_page->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch_page->position.vx = position->x.w.i;
    scratch_page->position.vy = position->y.w.i;
    scratch_page->position.vz = position->z.w.i;
    packet = state->packetCursor;
    render_state = &g_game_work;
    scratch_page->ot_index = RotTransPers(&scratch_page->position, (s32 *)&scratch_page->screen_origin, &scratch_page->depth_cue, &scratch_page->gte_flag);
    sprite->flags |= SPRITE_OFFSCREEN;
    depth = scratch_page->ot_index;
    /* The projection matrix address is held in the part cursor until the part list starts: a local of its own
     * for the matrix changes the compiled unit. */
    sprite_projection_matrix.t[2] = depth * 4;
    scratch_page->ot_index = depth - 0xA;
    scratch_page->ot_index -= depth_bias;
    if (scratch_page->ot_index < 0x1D6U) {
        PushMatrix();
        scratch_page->screen_origin.x -= 0xA0;
        screen_y = scratch_page->screen_origin.y;
        view_rot_x = render_state->view.camera_rotation.parts.camera_rotation_x;
        view_rot_y = render_state->view.camera_rotation.parts.camera_rotation_y;
        view_rot_z = render_state->view.camera_rotation.parts.viewAngle;
        screen_y -= 0x78;
        scratch_page->screen_origin.y = screen_y;
        scratch_page->scale.vx = view_rot_x;
        scratch_page->scale.vy = view_rot_y;
        scratch_page->scale.vz = view_rot_z;
        field_value = sprite->angle_x;
        view_y_angle = (u16)scratch_page->scale.vy;
        scratch_page->angles.vx = field_value;
        coord_offset = sprite->angle_z;
        coord_value = (u16)render_state->view.view_rotation_offset.vz;
        coord_offset -= view_y_angle;
        coord_value += coord_offset;
        scratch_page->angles.vz = coord_value;
        coord_offset = sprite->angle_y;
        coord_value = (u16)scratch_page->scale.vz;
        coord_offset -= 0x100;
        coord_value = (coord_value + 0x100) & 0x1FF;
        coord_offset += coord_value;
        scratch_page->angles.vy = coord_offset;
        scratch_page->sprite_offset_x = scratch_page->local_matrix.t[0] = sprite->offset_x;
        scratch_page->sprite_offset_y = scratch_page->local_matrix.t[1] = sprite->offset_y;
        RotMatrix(&scratch_page->angles, &scratch_page->local_matrix, view_y_angle, view_rot_z);
        scratch_page->scale.vx = sprite->scale_x;
        scratch_page->scale.vy = sprite->scale_y;
        scratch_page->scale.vz = ONE;
        ScaleMatrix(&scratch_page->local_matrix, &scratch_page->scale);
        CompMatrix(&sprite_projection_matrix, &scratch_page->local_matrix, &scratch_page->composed_matrix);
        SetTransMatrix(&scratch_page->composed_matrix);
        SetRotMatrix(&scratch_page->composed_matrix);
        render_data = sprite->source;
        scratch_page->render_flags = sprite->flags;
        for (;;) {
            if (!(render_data->flags & SPRITE_PART_CALLBACK)) {
                scratch_page->uv_u_start = render_data->data.texture.u0;
                scratch_page->uv_v_start = render_data->data.texture.v0;
                scratch_page->uv_u_extent = render_data->data.texture.width;
                scratch_page->uv_v_extent = render_data->data.texture.height;
                if ((render_data->flags ^ scratch_page->render_flags) & SPRITE_PART_FLIP_X) {
                    flipped_left_x = -(-effect->width / 2) - scratch_page->sprite_offset_x;
                    scratch_page->vertices[0].vx = scratch_page->vertices[2].vx = flipped_left_x;
                    right_x = flipped_left_x - effect->width;
                } else {
                    left_x = -effect->width / 2 - scratch_page->sprite_offset_x;
                    scratch_page->vertices[0].vx = scratch_page->vertices[2].vx = left_x;
                    coord_offset = (u16)effect->width;
                    right_x = left_x + coord_offset;
                }
                scratch_page->vertices[1].vx = scratch_page->vertices[3].vx = right_x;
                if ((render_data->flags ^ scratch_page->render_flags) & SPRITE_PART_FLIP_Y) {
                    flipped_top_y = effect->height - scratch_page->sprite_offset_y;
                    scratch_page->vertices[0].vy = scratch_page->vertices[1].vy = flipped_top_y;
                    bottom_y = flipped_top_y - effect->height;
                    scratch_page->vertices[2].vy = scratch_page->vertices[3].vy = bottom_y;
                } else {
                    top_y = -effect->height - scratch_page->sprite_offset_y;
                    scratch_page->vertices[0].vy = scratch_page->vertices[1].vy = top_y;
                    bottom_y = top_y + effect->height;
                    scratch_page->vertices[2].vy = scratch_page->vertices[3].vy = bottom_y;
                }
                /* BYTES: The projector writes each screen point as a packed word. */
                RotTransPers4(&scratch_page->vertices[0], &scratch_page->vertices[1],
                    &scratch_page->vertices[2], &scratch_page->vertices[3],
                    (s32 *)&scratch_page->projected_vertices[0],
                    (s32 *)&scratch_page->projected_vertices[1],
                    (s32 *)&scratch_page->projected_vertices[2],
                    (s32 *)&scratch_page->projected_vertices[3],
                    &scratch_page->depth_cue, &scratch_page->gte_flag);
                packet->x0 = scratch_page->projected_vertices[0].x + scratch_page->screen_origin.x;
                packet->y0 = scratch_page->projected_vertices[0].y + scratch_page->screen_origin.y;
                packet->x1 = scratch_page->projected_vertices[1].x + scratch_page->screen_origin.x;
                packet->y1 = scratch_page->projected_vertices[1].y + scratch_page->screen_origin.y;
                packet->x2 = scratch_page->projected_vertices[2].x + scratch_page->screen_origin.x;
                packet->y2 = scratch_page->projected_vertices[2].y + scratch_page->screen_origin.y;
                corner0_visible = 0;
                packet->x3 = scratch_page->projected_vertices[3].x + scratch_page->screen_origin.x;
                screen_y3 = scratch_page->projected_vertices[3].y + scratch_page->screen_origin.y;
                packet->y3 = screen_y3;
                if ((u16)(packet->x0 + 0x20) < 0x181) {
                    corner0_visible = (u16)(packet->y0 + 0x20) < 0x121;
                }
                corner1_visible = 0;
                if ((u16)(packet->x1 + 0x20) < 0x181) {
                    corner1_visible = (u16)(packet->y1 + 0x20) < 0x121;
                }
                corner2_visible = 0;
                first_two_visible = corner0_visible | corner1_visible;
                if ((u16)(packet->x2 + 0x20) < 0x181) {
                    corner2_visible = (u16)(packet->y2 + 0x20) < 0x121;
                }
                corner3_visible = 0;
                first_three_visible = first_two_visible | corner2_visible;
                if ((u16)(packet->x3 + 0x20) < 0x181) {
                    corner3_visible = (u16)(screen_y3 + 0x20) < 0x121;
                }
                if ((first_three_visible | corner3_visible) != 0) {

                    packet->tag.len = GPU_POLY_FT4_LENGTH;
                    sprite->flags &= ~SPRITE_OFFSCREEN;
                    scratch_page->uv_u_extent += scratch_page->uv_u_start - 1;
                    if (scratch_page->uv_u_extent & 0x100) {
                        scratch_page->uv_u_extent--;
                    }
                    scratch_page->uv_v_extent += scratch_page->uv_v_start - 1;
                    if (scratch_page->uv_v_extent & 0x100) {
                        scratch_page->uv_v_extent--;
                    }
                    scratch_page->uv_v_extent <<= 8;
                    scratch_page->uv_v_start <<= 8;
                    if (scratch_page->render_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + render_data->clut;
                    }
                    packet->tex0.halves.uv = scratch_page->uv_v_start + scratch_page->uv_u_start;
                    packet->tex1.halves.uv = scratch_page->uv_v_start + scratch_page->uv_u_extent;
                    if (sprite->tpage_abr != 0) {
                        packet->tex1.halves.attr = (render_data->tpage & ~BLEND_MASK) + sprite->tpage_abr;
                    } else {
                        packet->tex1.halves.attr = render_data->tpage;
                    }
                    packet->tex2.halves.uv = scratch_page->uv_v_extent | scratch_page->uv_u_start;
                    packet->tex3.halves.uv = scratch_page->uv_v_extent | scratch_page->uv_u_extent;
                    if (packet->x0 > packet->x3) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                    }
                    if (packet->y0 > packet->y3) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }
                    sprite->color.c.code = render_data->code;
                    if (scratch_page->render_flags & SPRITE_SET_SEMI_TRANS) {
                        if (scratch_page->render_flags & SPRITE_SEMI_TRANS) {
                            sprite->color.c.code |= GPU_CODE_SEMI_TRANS;
                        } else {
                            sprite->color.c.code &= ~GPU_CODE_SEMI_TRANS;
                        }
                    }
                    packet->color.word = sprite->color.word;
                    addPrim(&scratch_page->ordering_table[scratch_page->ot_index], packet);
                    packet++;
                }
            } else {
                draw_callback = render_data->data.callback;
                if (draw_callback != NULL) {
                    packet = draw_callback(effect, position, sprite, render_data, packet);
                }
            }
            if ((s8)render_data->flags < 0) {
                break;
            }
            render_data++;
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet;
}
