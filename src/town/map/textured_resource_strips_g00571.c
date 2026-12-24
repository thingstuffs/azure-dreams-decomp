/* Textured resource strips. */
#include "shared/sprite_part_command.h"
#include "town/map/textured_resource_strips_g00571.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu.h"
#include "town/menu/motion.h"

/* Process linked states until a nonzero signed 16-bit result or the end of the chain. */
s32 emit_linked_segment_chain(MenuAnimationPhaseObject *state, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    u16 result;

    for (;;) {
        result = emit_bidirectional_angular_segments(state, position, sprite);
        if ((result << 0x10) != 0) {
            return (s16)result;
        }

        next = NODE_HEADER(state)->chain_next;
        if (next == 0) {
            return (s16)result;
        }

        state = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
}

/* Emits segments in both angular directions and updates the town output pointer. */
s32 emit_bidirectional_angular_segments(MenuAnimationPhaseObject *object, ObjectPosition *position, SpriteFrameState *sprite)
{
    TownStripScratch *scratch;
    GameWork *global_base;
    GpuContext *town;
    void *output;
    void *next_output;
    GpuContext *end_town;
    SpritePartCommand *context_data;
    u16 origin_y;
    u16 origin_x;
    s16 forward_angle;
    s16 reverse_angle;
    s16 x;
    s16 y;
    s32 wave_x;
    s32 far_x;
    s32 base_x;

    scratch = (TownStripScratch *)0x1F800000;
    global_base = &g_game_work;
    town = g_game_work.draw_buffer;
    output = town->packetCursor;
    scratch->order_table = (u8 *)town + 0x8B0;
    origin_y = town_display_offset_y;
    origin_x = town_display_offset;
    context_data = sprite->source;
    scratch->texture_table = sprite->source;
    sprite->color.c.code = context_data->code;

    forward_angle = reverse_angle = (u8)object->phase + 0xC00 - ((g_game_work.view.camera_rotation.parts.viewAngle + 0x80) & 0xF00);
    y = rcos(forward_angle) * 6 - origin_y;
    x = rsin(forward_angle) * 6 - origin_x;
    for (;;) {
        scratch->data70 = scratch->data80 = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        forward_angle += 0x80;
        scratch->data72 = scratch->data82 = wave_x;
        y = rcos(forward_angle) * 6 - origin_y;
        x = rsin(forward_angle) * 6 - origin_x;
        scratch->data78 = scratch->data88 = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->data7A = scratch->data8A = far_x;
        next_output = project_visible_textured_strips(object, sprite, scratch, output, 0);
        if (next_output == 0) {
            break;
        }
        output = next_output;

        scratch->data70 = scratch->data80 = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        forward_angle += 0x80;
        scratch->data72 = scratch->data82 = wave_x;
        y = rcos(forward_angle) * 6 - origin_y;
        x = rsin(forward_angle) * 6 - origin_x;
        scratch->data78 = scratch->data88 = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->data7A = scratch->data8A = far_x;
        next_output = project_visible_textured_strips(object, sprite, scratch, output, 1);
        if (next_output == 0) {
            break;
        }
        output = next_output;
    }
    y = rcos(reverse_angle) * 6 - origin_y;
    x = rsin(reverse_angle) * 6 - origin_x;
    for (;;) {
        scratch->data78 = scratch->data88 = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        reverse_angle -= 0x80;
        scratch->data7A = scratch->data8A = wave_x;
        y = rcos(reverse_angle) * 6 - origin_y;
        x = rsin(reverse_angle) * 6 - origin_x;
        scratch->data70 = scratch->data80 = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->data72 = scratch->data82 = far_x;
        next_output = project_visible_textured_strips(object, sprite, scratch, output, 1);
        if (next_output == 0) {
            break;
        }
        output = next_output;

        scratch->data78 = scratch->data88 = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        reverse_angle -= 0x80;
        scratch->data7A = scratch->data8A = wave_x;
        y = rcos(reverse_angle) * 6 - origin_y;
        x = rsin(reverse_angle) * 6 - origin_x;
        scratch->data70 = scratch->data80 = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->data72 = scratch->data82 = far_x;
        next_output = project_visible_textured_strips(object, sprite, scratch, output, 0);
        if (next_output == 0) {
            break;
        }
        output = next_output;
    }
    end_town = global_base->draw_buffer;
    end_town->packetCursor = output;
    return 0;
}

/* Projects and draws visible textured strips, returning the next free primitive. */
void *project_visible_textured_strips(MenuAnimationPhaseObject *origin, SpriteFrameState *sprite, TownStripScratch *draw_state, void *prim_buffer, u16 texture_index) {
    u8 *buckets[2];
    u16 base_shade;
    u16 screen_y;
    s16 strip_shade;
    s32 strip_offset;
    s16 shade;
    s32 uv_top;
    s32 uv_value;
    s32 bucket_offset;
    u8 *bucket;
    s32 uv_left;
    s32 third_visible;
    s32 first_three_visible;
    s32 first_pair_visible;
    s32 corner_visible;
    u16 origin_x;
    s32 right_u;
    u32 bucket_index;
    POLY_FT4 *right_quad;
    void *draw_mode;
    POLY_FT4 *right_colors;
    void *packet_cursor;
    u8 **entry_cursor;
    s32 half_index;
    u8 *texture_entry;
    S_800A41D8_7 *texture;
    s32 strip_index;
    u8 **bucket_list;
    u8 **bucket_slot;
    u8 *bucket_addr;
    s32 visible_count;

    visible_count = 0;
    strip_index = 0;
    bucket_list = buckets;
    origin_x = origin->offset;
    base_shade = origin->value;
    draw_state->vertex0_z = draw_state->vertex1_z = origin_x - 0x6200;
    draw_state->vertex2_z = draw_state->vertex3_z = origin_x - 0x5400;
    do {
        draw_state->vertex0_z += 0xE00;
        draw_state->vertex1_z += 0xE00;
        draw_state->vertex2_z += 0xE00;
        draw_state->vertex3_z += 0xE00;
        if (func_80065610(&draw_state->data70, &draw_state->data78, &draw_state->data80, &draw_state->data88,
            &draw_state->unk_F0, &draw_state->unk_F4, &draw_state->unk_F8, &draw_state->unk_FC, &draw_state->unk_90,
            &draw_state->pad_94[0x2C], &draw_state->pad_94[0]) > 0) {
            first_pair_visible = 0;
            if ((u32)((draw_state->unk_F0.at00.v + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->unk_F0.at02.v + 0x20;
                first_pair_visible = screen_y < 0x121;
            }
            corner_visible = 0;
            if ((u32)((draw_state->unk_F4.at00.v + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->unk_F4.at02.v + 0x20;
                corner_visible = screen_y < 0x121;
            }
            third_visible = 0;
            first_pair_visible |= corner_visible;
            if ((u32)((draw_state->unk_F8.at00.v + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->unk_F8.at02.v + 0x20;
                third_visible = screen_y < 0x121;
            }
            corner_visible = 0;
            first_three_visible = first_pair_visible | third_visible;
            if ((u32)((draw_state->unk_FC.at00.v + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->unk_FC.at02.v + 0x20;
                corner_visible = screen_y < 0x121;
            }
            if ((first_three_visible | corner_visible) != 0) {
                S_800A41D8_2 *left_view;
                S_800A41D8_2 *shade_view;

                right_quad = prim_buffer + 0x28;
                left_view = prim_buffer;
                left_view->unk_08 = draw_state->unk_F0.at00u.v;
                left_view->unk_18 = draw_state->unk_F8.at00u.v;
                left_view->unk_38 = draw_state->unk_F4.at00u.v;
                left_view->unk_48 = draw_state->unk_FC.at00u.v;
                left_view->unk_10 = right_quad->x0 = ((s16)draw_state->unk_F0.at00.v
                    + (s16)draw_state->unk_F4.at00.v) >> 1;
                left_view->unk_20 = right_quad->x2 = ((s16)draw_state->unk_F8.at00.v
                    + (s16)draw_state->unk_FC.at00.v) >> 1;
                left_view->unk_12 = right_quad->y0 = ((s16)draw_state->unk_F0.at02.v
                    + (s16)draw_state->unk_F4.at02.v) >> 1;
                left_view->unk_22 = right_quad->y2 = ((s16)draw_state->unk_F8.at02.v
                    + (s16)draw_state->unk_FC.at02.v) >> 1;
                strip_offset = (s16) draw_state->vertex0_z % 3584;
                draw_state->unk_90 = strip_offset;
                draw_state->unk_90 = strip_offset / 256;
                strip_shade = (base_shade + (strip_index * 0xE)) - 0x40;
                shade = 0x80;
                if (strip_shade < 0x81) {
                    shade = strip_shade;
                    if (strip_shade < 0) {
                        shade = 0;
                    }
                }
                half_index = 0;
                right_colors = prim_buffer + 0x28;
                shade_view = prim_buffer;
                shade_view->unk_06 = shade;
                right_colors->b0 = shade;
                shade_view->unk_05 = shade;
                right_colors->g0 = shade;
                shade_view->unk_04 = shade;
                shade_view->unk_2C = shade;
                texture_entry = draw_state->texture_table + ((((strip_index & 1) * 2) + ((texture_index
                    << 0x10) >> 0xE)) * 0xC);
                do {
                    POLY_FT4 *quad_view = prim_buffer;
                    S_800A41D8_2 *uv_view = prim_buffer;
                    SetPolyFT4(prim_buffer);
                    quad_view->code =
                        quad_view->code | (sprite->color.c.code & 2);
                    texture = (S_800A41D8_7 *)texture_entry;
                    draw_state->unk_08 = texture->unk_08;
                    draw_state->uv_top.n = texture->unk_09;
                    uv_left = draw_state->unk_08;
                    uv_top = draw_state->uv_top.v;
                    draw_state->uv_right = texture->unk_0A;
                    uv_value = uv_top;
                    draw_state->unk_14 = texture->unk_0B;
                    uv_top <<= 8;
                    draw_state->uv_top.n = uv_top;
                    uv_value += draw_state->unk_14;
                    uv_value <<= 8;
                    draw_state->unk_14 = uv_value;
                    draw_state->uv_right += uv_left;
                    uv_view->uv_0 = ((uv_top + draw_state->unk_08)
                        | (texture->unk_06 << 0x10));
                    uv_view->uv_1 = ((draw_state->uv_top.n
                        + draw_state->uv_right) | (texture->unk_04 << 0x10));
                    uv_view->uv_2 = draw_state->unk_14 + draw_state->unk_08;
                    right_u = (u8)(quad_view->u1 - 1);
                    uv_view->uv_3 = draw_state->unk_14 + draw_state->uv_right;
                    do {
                        quad_view->u1 = right_u;
                    } while (0);
                    quad_view->u3--;
                    quad_view->v2--;
                    quad_view->v3--;
                    AddPrim(draw_state->order_table
                        + (((u32)((0 - ((texture_entry - draw_state->texture_table) * 0x55555555))
                        >> 2) / 12) * 4), prim_buffer);
                    bucket_index = (u32)((0 - ((texture_entry
                        - draw_state->texture_table) * 0x55555555)) >> 2) / 12;
                    prim_buffer += 0x28;
                    bucket_offset = half_index * 4;
                    half_index++;
                    bucket_slot = (u8 **)(bucket_offset + (unsigned long)bucket_list);
                    texture_entry += 0xC;
                    bucket_addr = draw_state->order_table;
                    bucket_addr += bucket_index * 4;
                    *bucket_slot = bucket_addr;
                } while (half_index < 2);
                packet_cursor = prim_buffer;
                half_index = 0;
                entry_cursor = bucket_list;
                while (half_index < 2) {
                    SetDrawMode(packet_cursor, 1, 0, GetTPage(0, 0, 0x140, 0) & 0xFFFF, 0);
                    draw_mode = packet_cursor;
                    packet_cursor += 0xC;
                    bucket = *entry_cursor;
                    entry_cursor++;
                    half_index++;
                    AddPrim(bucket, draw_mode);
                }
                prim_buffer = packet_cursor;
                visible_count++;
            }
        }
        strip_index++;
    } while (strip_index < 0xE);
    if (visible_count == 0) {
        return 0;
    }
    return prim_buffer;
}

/* Creates an object with the selected resource and initializes its display and state. */
void create_resource_display_object(s16 resource_index) {

    ObjectNodeHeader *object;
    MenuAnimationPhaseObject *object_state;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        object->update_callback = advance_animation_phase_and_frame;
        register_node(object, emit_linked_segment_chain);
        object->sprite->source = town_strip_display_sources[resource_index];
        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xE0;
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        position = object->position;
        town_display_offset_y = 0;
        position->x.w.i = 0;
        position = object->position;
        town_display_offset = 0;
        position->y.w.i = 0;
        position = object->position;
        position->z.w.i = 0x4000;
        object_state = NODE_BODY(object);
        object_state->state = resource_index;
        object_state->transition = 0;
        object_state->step = 0;
        object_state->target = 0x80;
    }
}
