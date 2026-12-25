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
    SpriteQuadScratch *scratch;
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

    scratch = SPRITE_SCRATCH;
    global_base = &g_game_work;
    town = g_game_work.draw_buffer;
    output = town->packetCursor;
    scratch->ordering_table = &town->orderTag[GPU_ORDER_DEPTH_BASE + 512];
    origin_y = town_display_offset_y;
    origin_x = town_display_offset;
    context_data = sprite->source;
    scratch->texture_entries = sprite->source;
    sprite->color.c.code = context_data->code;

    forward_angle = reverse_angle = (u8)object->phase + 0xC00 - ((g_game_work.view.camera_rotation.parts.viewAngle + 0x80) & 0xF00);
    y = rcos(forward_angle) * 6 - origin_y;
    x = rsin(forward_angle) * 6 - origin_x;
    for (;;) {
        scratch->vertices[0].vx = scratch->vertices[2].vx = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        forward_angle += 0x80;
        scratch->vertices[0].vy = scratch->vertices[2].vy = wave_x;
        y = rcos(forward_angle) * 6 - origin_y;
        x = rsin(forward_angle) * 6 - origin_x;
        scratch->vertices[1].vx = scratch->vertices[3].vx = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[1].vy = scratch->vertices[3].vy = far_x;
        next_output = project_visible_textured_strips(object, sprite, scratch, output, 0);
        if (next_output == 0) {
            break;
        }
        output = next_output;

        scratch->vertices[0].vx = scratch->vertices[2].vx = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        forward_angle += 0x80;
        scratch->vertices[0].vy = scratch->vertices[2].vy = wave_x;
        y = rcos(forward_angle) * 6 - origin_y;
        x = rsin(forward_angle) * 6 - origin_x;
        scratch->vertices[1].vx = scratch->vertices[3].vx = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[1].vy = scratch->vertices[3].vy = far_x;
        next_output = project_visible_textured_strips(object, sprite, scratch, output, 1);
        if (next_output == 0) {
            break;
        }
        output = next_output;
    }
    y = rcos(reverse_angle) * 6 - origin_y;
    x = rsin(reverse_angle) * 6 - origin_x;
    for (;;) {
        scratch->vertices[1].vx = scratch->vertices[3].vx = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        reverse_angle -= 0x80;
        scratch->vertices[1].vy = scratch->vertices[3].vy = wave_x;
        y = rcos(reverse_angle) * 6 - origin_y;
        x = rsin(reverse_angle) * 6 - origin_x;
        scratch->vertices[0].vx = scratch->vertices[2].vx = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[0].vy = scratch->vertices[2].vy = far_x;
        next_output = project_visible_textured_strips(object, sprite, scratch, output, 1);
        if (next_output == 0) {
            break;
        }
        output = next_output;

        scratch->vertices[1].vx = scratch->vertices[3].vx = y;
        base_x = x;
        if (object->state != 0) {
            wave_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        reverse_angle -= 0x80;
        scratch->vertices[1].vy = scratch->vertices[3].vy = wave_x;
        y = rcos(reverse_angle) * 6 - origin_y;
        x = rsin(reverse_angle) * 6 - origin_x;
        scratch->vertices[0].vx = scratch->vertices[2].vx = y;
        base_x = x;
        if (object->state != 0) {
            far_x = base_x - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_x = base_x + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[0].vy = scratch->vertices[2].vy = far_x;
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
void *project_visible_textured_strips(MenuAnimationPhaseObject *origin, SpriteFrameState *sprite, SpriteQuadScratch *draw_state, void *prim_buffer, u16 texture_index) {
    u32 *buckets[2];
    u16 base_shade;
    u16 screen_y;
    s16 strip_shade;
    s32 strip_offset;
    s16 shade;
    s32 uv_top;
    s32 uv_value;
    u32 *bucket;
    s32 uv_left;
    s32 third_visible;
    s32 first_three_visible;
    s32 first_pair_visible;
    s32 corner_visible;
    u16 origin_x;
    s32 right_u;
    u32 bucket_index;
    void *draw_mode;
    void *packet_cursor;
    u32 **entry_cursor;
    s32 half_index;
    SpritePartCommand *texture_entry;
    s32 strip_index;
    u32 **bucket_list;
    s32 visible_count;
    s32 bucket_offset;
    u32 **bucket_slot;
    u32 *bucket_addr;

    visible_count = 0;
    strip_index = 0;
    bucket_list = buckets;
    origin_x = origin->offset;
    base_shade = origin->value;
    draw_state->vertices[0].vz = draw_state->vertices[1].vz = origin_x - 0x6200;
    draw_state->vertices[2].vz = draw_state->vertices[3].vz = origin_x - 0x5400;
    do {
        draw_state->vertices[0].vz += 0xE00;
        draw_state->vertices[1].vz += 0xE00;
        draw_state->vertices[2].vz += 0xE00;
        draw_state->vertices[3].vz += 0xE00;
        if (func_80065610(&draw_state->vertices[0], &draw_state->vertices[1], &draw_state->vertices[2], &draw_state->vertices[3],
            &draw_state->projected_vertices[0], &draw_state->projected_vertices[1],
            &draw_state->projected_vertices[2], &draw_state->projected_vertices[3], &draw_state->depth_cue,
            &draw_state->sort_depth, &draw_state->gte_flag) > 0) {
            first_pair_visible = 0;
            if ((u32)((draw_state->projected_vertices[0].x + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->projected_vertices[0].y + 0x20;
                first_pair_visible = screen_y < 0x121;
            }
            corner_visible = 0;
            if ((u32)((draw_state->projected_vertices[1].x + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->projected_vertices[1].y + 0x20;
                corner_visible = screen_y < 0x121;
            }
            third_visible = 0;
            first_pair_visible |= corner_visible;
            if ((u32)((draw_state->projected_vertices[2].x + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->projected_vertices[2].y + 0x20;
                third_visible = screen_y < 0x121;
            }
            corner_visible = 0;
            first_three_visible = first_pair_visible | third_visible;
            if ((u32)((draw_state->projected_vertices[3].x + 0x20) & 0xFFFF) < 0x181) {
                screen_y = draw_state->projected_vertices[3].y + 0x20;
                corner_visible = screen_y < 0x121;
            }
            if ((first_three_visible | corner_visible) != 0) {
                SpriteQuadPacket *left_quad;
                SpriteQuadPacket *right_quad;
                SpriteQuadPacket *right_colors;
                SpriteQuadPacket *quads;

                right_quad = prim_buffer + 0x28;
                left_quad = prim_buffer;
                /* BYTES: each projected corner is copied as one word; copying the halves takes two stores. */
                *(s32 *)&left_quad->x0 = *(s32 *)&draw_state->projected_vertices[0];
                /* BYTES: each projected corner is copied as one word; copying the halves takes two stores. */
                *(s32 *)&left_quad->x2 = *(s32 *)&draw_state->projected_vertices[2];
                /* BYTES: each projected corner is copied as one word; copying the halves takes two stores. */
                *(s32 *)&left_quad[1].x1 = *(s32 *)&draw_state->projected_vertices[1];
                /* BYTES: each projected corner is copied as one word; copying the halves takes two stores. */
                *(s32 *)&left_quad[1].x3 = *(s32 *)&draw_state->projected_vertices[3];
                left_quad->x1 = right_quad->x0 = ((s16)draw_state->projected_vertices[0].x
                    + (s16)draw_state->projected_vertices[1].x) >> 1;
                left_quad->x3 = right_quad->x2 = ((s16)draw_state->projected_vertices[2].x
                    + (s16)draw_state->projected_vertices[3].x) >> 1;
                left_quad->y1 = right_quad->y0 = ((s16)draw_state->projected_vertices[0].y
                    + (s16)draw_state->projected_vertices[1].y) >> 1;
                left_quad->y3 = right_quad->y2 = ((s16)draw_state->projected_vertices[2].y
                    + (s16)draw_state->projected_vertices[3].y) >> 1;
                strip_offset = (s16) draw_state->vertices[0].vz % 3584;
                draw_state->depth_cue = strip_offset;
                draw_state->depth_cue = strip_offset / 256;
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
                quads = prim_buffer;
                quads->color.c.b = shade;
                right_colors->color.c.b = shade;
                quads->color.c.g = shade;
                right_colors->color.c.g = shade;
                quads->color.c.r = shade;
                quads[1].color.c.r = shade;
                texture_entry = draw_state->texture_entries + (((strip_index & 1) * 2) + (s16)texture_index * 4);
                do {
                    SpriteQuadPacket *quad = prim_buffer;

                    SetPolyFT4(prim_buffer);
                    quad->color.c.code |= sprite->color.c.code & 2;
                    draw_state->uv_u_start = texture_entry->data.texture.u0;
                    draw_state->uv_v_start = texture_entry->data.texture.v0;
                    uv_left = draw_state->uv_u_start;
                    /* BYTES: the start row just stored is loaded again; a plain read reuses the stored register. */
                    uv_top = *(volatile u32 *)&draw_state->uv_v_start;
                    draw_state->uv_u_extent = texture_entry->data.texture.width;
                    uv_value = uv_top;
                    draw_state->uv_v_extent = texture_entry->data.texture.height;
                    uv_top <<= 8;
                    draw_state->uv_v_start = uv_top;
                    uv_value += draw_state->uv_v_extent;
                    uv_value <<= 8;
                    draw_state->uv_v_extent = uv_value;
                    draw_state->uv_u_extent += uv_left;
                    quad->tex0.word = ((uv_top + draw_state->uv_u_start)
                        | (texture_entry->clut << 0x10));
                    quad->tex1.word = ((draw_state->uv_v_start
                        + draw_state->uv_u_extent) | ((s16)texture_entry->tpage << 0x10));
                    quad->tex2.halves.uv = draw_state->uv_v_extent + draw_state->uv_u_start;
                    right_u = (u8)(quad->tex1.bytes.u - 1);
                    quad->tex3.halves.uv = draw_state->uv_v_extent + draw_state->uv_u_extent;
                    do {
                        quad->tex1.bytes.u = right_u;
                    } while (0);
                    quad->tex3.bytes.u--;
                    quad->tex2.bytes.v--;
                    quad->tex3.bytes.v--;
                    AddPrim(&draw_state->ordering_table[(texture_entry - draw_state->texture_entries) / 12U],
                        prim_buffer);
                    bucket_index = (texture_entry - draw_state->texture_entries) / 12U;
                    prim_buffer += sizeof(SpriteQuadPacket);
                    bucket_offset = half_index * 4;
                    half_index++;
                    bucket_slot = (u32 **)(bucket_offset + (unsigned long)bucket_list);
                    texture_entry++;
                    bucket_addr = draw_state->ordering_table;
                    bucket_addr += bucket_index;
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
