/* Textured resource strips. */
#include "shared/sprite_part_command.h"
#include "town/person/angel/animated_wave_strips.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu.h"
#include "town/menu/motion.h"

/* Process linked states until a nonzero signed 16-bit result or the end of the chain. */
s32 emit_linked_segment_chain(MenuAnimationPhaseObject *anim, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    u16 result;

    for (;;) {
        result = emit_bidirectional_angular_segments(anim, position, sprite);
        if ((result << 16) != 0) {
            return (s16)result;
        }

        next = NODE_HEADER(anim)->chain_next;
        if (next == NULL) {
            return (s16)result;
        }

        anim = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
}

/* Emits segments in both angular directions and updates the town output pointer. */
s32 emit_bidirectional_angular_segments(MenuAnimationPhaseObject *object, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    SpriteQuadScratch *scratch;
    GameWork *game_work;
    GpuContext *draw_buffer;
    SpriteQuadPacket *packet_cursor;
    SpriteQuadPacket *next_packet;
    GpuContext *final_buffer;
    SpritePartCommand *commands;
    u16 offset_x;
    u16 offset_y;
    s16 forward_angle;
    s16 reverse_angle;
    s16 y;
    s16 x;
    s32 wave_y;
    s32 far_y;
    s32 base_y;

    scratch = SPRITE_SCRATCH;
    game_work = &g_game_work;
    draw_buffer = g_game_work.draw_buffer;
    packet_cursor = draw_buffer->packetCursor;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + 512];
    offset_x = town_strip_display_offset_x;
    offset_y = town_strip_display_offset_y;
    commands = sprite->source;
    scratch->texture_entries = sprite->source;
    sprite->color.c.cd = commands->code;

    forward_angle = reverse_angle =
        (u8)object->strip_angle + 0xC00 - ((g_game_work.view.camera_rotation.parts.viewAngle + 0x80) & 0xF00);
    x = rcos(forward_angle) * 6 - offset_x;
    y = rsin(forward_angle) * 6 - offset_y;
    for (;;) {
        scratch->vertices[0].vx = scratch->vertices[2].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            wave_y = base_y - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_y = base_y + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        forward_angle += 0x80;
        scratch->vertices[0].vy = scratch->vertices[2].vy = wave_y;
        x = rcos(forward_angle) * 6 - offset_x;
        y = rsin(forward_angle) * 6 - offset_y;
        scratch->vertices[1].vx = scratch->vertices[3].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            far_y = base_y - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_y = base_y + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[1].vy = scratch->vertices[3].vy = far_y;
        next_packet = project_visible_textured_strips(object, sprite, scratch, packet_cursor, 0);
        if (next_packet == NULL) {
            break;
        }
        packet_cursor = next_packet;

        scratch->vertices[0].vx = scratch->vertices[2].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            wave_y = base_y - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_y = base_y + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        forward_angle += 0x80;
        scratch->vertices[0].vy = scratch->vertices[2].vy = wave_y;
        x = rcos(forward_angle) * 6 - offset_x;
        y = rsin(forward_angle) * 6 - offset_y;
        scratch->vertices[1].vx = scratch->vertices[3].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            far_y = base_y - (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_y = base_y + (rsin(forward_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[1].vy = scratch->vertices[3].vy = far_y;
        next_packet = project_visible_textured_strips(object, sprite, scratch, packet_cursor, 1);
        if (next_packet == NULL) {
            break;
        }
        packet_cursor = next_packet;
    }
    x = rcos(reverse_angle) * 6 - offset_x;
    y = rsin(reverse_angle) * 6 - offset_y;
    for (;;) {
        scratch->vertices[1].vx = scratch->vertices[3].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            wave_y = base_y - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_y = base_y + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        reverse_angle -= 0x80;
        scratch->vertices[1].vy = scratch->vertices[3].vy = wave_y;
        x = rcos(reverse_angle) * 6 - offset_x;
        y = rsin(reverse_angle) * 6 - offset_y;
        scratch->vertices[0].vx = scratch->vertices[2].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            far_y = base_y - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_y = base_y + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[0].vy = scratch->vertices[2].vy = far_y;
        next_packet = project_visible_textured_strips(object, sprite, scratch, packet_cursor, 1);
        if (next_packet == NULL) {
            break;
        }
        packet_cursor = next_packet;

        scratch->vertices[1].vx = scratch->vertices[3].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            wave_y = base_y - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            wave_y = base_y + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        reverse_angle -= 0x80;
        scratch->vertices[1].vy = scratch->vertices[3].vy = wave_y;
        x = rcos(reverse_angle) * 6 - offset_x;
        y = rsin(reverse_angle) * 6 - offset_y;
        scratch->vertices[0].vx = scratch->vertices[2].vx = x;
        base_y = y;
        if (object->resource_index != STRIP_WAVE_ADD) {
            far_y = base_y - (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        } else {
            far_y = base_y + (rsin(reverse_angle * 4 + (object->frame << 5)) >> 1);
        }
        scratch->vertices[0].vy = scratch->vertices[2].vy = far_y;
        next_packet = project_visible_textured_strips(object, sprite, scratch, packet_cursor, 0);
        if (next_packet == NULL) {
            break;
        }
        packet_cursor = next_packet;
    }
    final_buffer = game_work->draw_buffer;
    final_buffer->packetCursor = packet_cursor;
    return 0;
}

/* Projects and draws the visible textured strips; returns the next free packet address, or 0 if no strip was
 * visible. */
SpriteQuadPacket *project_visible_textured_strips(MenuAnimationPhaseObject *anim, SpriteFrameState *sprite,
                                                  SpriteQuadScratch *draw_state, SpriteQuadPacket *prim_buffer,
                                                  u16 texture_group) {
    u32 *buckets[2];
    u16 base_shade;
    u16 biased_y;
    s16 strip_shade;
    s32 strip_offset;
    s16 shade;
    s32 uv_top;
    s32 bottom_v;
    s32 uv_left;
    s32 third_visible;
    s32 first_three_visible;
    s32 any_first_two;
    s32 corner_visible;
    u16 offset_z;
    s32 right_u;
    u32 bucket_index;
    DR_MODE *draw_mode;
    s32 half_index;
    SpritePartCommand *texture_entry;
    s32 strip_index;
    s32 visible_count;
    u32 *bucket_addr;

    visible_count = 0;
    strip_index = 0;
    offset_z = anim->strip_z_offset;
    base_shade = anim->base_shade;
    draw_state->vertices[0].vz = draw_state->vertices[1].vz = offset_z - 25088;
    draw_state->vertices[2].vz = draw_state->vertices[3].vz = offset_z - 21504;
    do {
        draw_state->vertices[0].vz += 3584;
        draw_state->vertices[1].vz += 3584;
        draw_state->vertices[2].vz += 3584;
        draw_state->vertices[3].vz += 3584;
        if (RotNclip4(&draw_state->vertices[0], &draw_state->vertices[1], &draw_state->vertices[2],
                      &draw_state->vertices[3], &draw_state->projected_vertices[0].word,
                      &draw_state->projected_vertices[1].word, &draw_state->projected_vertices[2].word,
                      &draw_state->projected_vertices[3].word, &draw_state->depth_cue, &draw_state->sort_depth,
                      &draw_state->gte_flag) > 0) {
            any_first_two = 0;
            if ((u32)((draw_state->projected_vertices[0].point.x + 32) & 0xFFFF) < 385) {
                biased_y = draw_state->projected_vertices[0].point.y + 32;
                any_first_two = biased_y < 289;
            }
            corner_visible = 0;
            if ((u32)((draw_state->projected_vertices[1].point.x + 32) & 0xFFFF) < 385) {
                biased_y = draw_state->projected_vertices[1].point.y + 32;
                corner_visible = biased_y < 289;
            }
            third_visible = 0;
            any_first_two |= corner_visible;
            if ((u32)((draw_state->projected_vertices[2].point.x + 32) & 0xFFFF) < 385) {
                biased_y = draw_state->projected_vertices[2].point.y + 32;
                third_visible = biased_y < 289;
            }
            corner_visible = 0;
            first_three_visible = any_first_two | third_visible;
            if ((u32)((draw_state->projected_vertices[3].point.x + 32) & 0xFFFF) < 385) {
                biased_y = draw_state->projected_vertices[3].point.y + 32;
                corner_visible = biased_y < 289;
            }
            if ((first_three_visible | corner_visible) != 0) {
                SpriteQuadPacket *left_quad;
                SpriteQuadPacket *right_quad;
                SpriteQuadPacket *right_packet;
                SpriteQuadPacket *quads;

                right_quad = prim_buffer + 1;
                left_quad = prim_buffer;
                left_quad->xy0.word = draw_state->projected_vertices[0].word;
                left_quad->xy2.word = draw_state->projected_vertices[2].word;
                left_quad[1].xy1.word = draw_state->projected_vertices[1].word;
                left_quad[1].xy3.word = draw_state->projected_vertices[3].word;
                left_quad->xy1.parts.x = right_quad->xy0.parts.x =
                    ((s16)draw_state->projected_vertices[0].point.x + (s16)draw_state->projected_vertices[1].point.x) >>
                    1;
                left_quad->xy3.parts.x = right_quad->xy2.parts.x =
                    ((s16)draw_state->projected_vertices[2].point.x + (s16)draw_state->projected_vertices[3].point.x) >>
                    1;
                left_quad->xy1.parts.y = right_quad->xy0.parts.y =
                    ((s16)draw_state->projected_vertices[0].point.y + (s16)draw_state->projected_vertices[1].point.y) >>
                    1;
                left_quad->xy3.parts.y = right_quad->xy2.parts.y =
                    ((s16)draw_state->projected_vertices[2].point.y + (s16)draw_state->projected_vertices[3].point.y) >>
                    1;
                strip_offset = (s16)draw_state->vertices[0].vz % 3584;
                draw_state->depth_cue = strip_offset;
                draw_state->depth_cue = strip_offset / 256;
                strip_shade = (base_shade + (strip_index * 0xE)) - 0x40;
                shade = COLOR_NEUTRAL_LEVEL;
                if (strip_shade < 0x81) {
                    shade = strip_shade;
                    if (strip_shade < 0) {
                        shade = 0;
                    }
                }
                half_index = 0;
                right_packet = prim_buffer + 1;
                quads = prim_buffer;
                quads->color.c.b = shade;
                right_packet->color.c.b = shade;
                quads->color.c.g = shade;
                right_packet->color.c.g = shade;
                quads->color.c.r = shade;
                quads[1].color.c.r = shade;
                texture_entry = draw_state->texture_entries + (((strip_index & 1) * 2) + (s16)texture_group * 4);
                do {
                    SpriteQuadPacket *quad = prim_buffer;

                    SetPolyFT4((POLY_FT4 *)prim_buffer);
                    quad->color.c.cd |= sprite->color.c.cd & GPU_CODE_SEMI_TRANS;
                    draw_state->uv_u_start = texture_entry->data.texture.u0;
                    draw_state->uv_v_start = texture_entry->data.texture.v0;
                    uv_left = draw_state->uv_u_start;
                    /* BYTES: the start row just stored is loaded again; a plain read reuses the stored register. */
                    uv_top = *(volatile u32 *)&draw_state->uv_v_start;
                    draw_state->uv_u_extent = texture_entry->data.texture.width;
                    bottom_v = uv_top;
                    draw_state->uv_v_extent = texture_entry->data.texture.height;
                    uv_top <<= SPRITE_UV_COMPONENT_BITS;
                    draw_state->uv_v_start = uv_top;
                    bottom_v += draw_state->uv_v_extent;
                    bottom_v <<= SPRITE_UV_COMPONENT_BITS;
                    draw_state->uv_v_extent = bottom_v;
                    draw_state->uv_u_extent += uv_left;
                    quad->tex0.word = ((uv_top + draw_state->uv_u_start) |
                                       (texture_entry->clut << 16));
                    quad->tex1.word =
                        ((draw_state->uv_v_start + draw_state->uv_u_extent) | ((s16)texture_entry->tpage << 16));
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
                    prim_buffer++;
                    texture_entry++;
                    bucket_addr = draw_state->ordering_table;
                    bucket_addr += bucket_index;
                    buckets[half_index] = bucket_addr;
                    half_index++;
                } while (half_index < 2);
                draw_mode = (DR_MODE *)prim_buffer;
                for (half_index = 0; half_index < 2; half_index++) {
                    SetDrawMode(draw_mode, 1, GPU_DITHER_OFF,
                                GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 320, 0) & 0xFFFF, NULL);
                    AddPrim(buckets[half_index], draw_mode++);
                }
                prim_buffer = (SpriteQuadPacket *)draw_mode;
                visible_count++;
            }
        }
        strip_index++;
    } while (strip_index < 0xE);
    if (visible_count == 0) {
        return NULL;
    }
    return prim_buffer;
}

/* Create an animated strip display from the selected resource with an initial scroll step of 0x80. */
void create_animated_strip_display(s16 resource_index) {

    ObjectNodeHeader *object;
    MenuAnimationPhaseObject *anim;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        object->update_callback = update_animation_phase_and_frame;
        register_node(object, emit_linked_segment_chain);
        object->sprite->source = town_strip_display_sources[resource_index];
        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xE0;
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        position = object->position;
        town_strip_display_offset_x = 0;
        position->x.w.i = 0;
        position = object->position;
        town_strip_display_offset_y = 0;
        position->y.w.i = 0;
        position = object->position;
        position->z.w.i = 0x4000;
        anim = NODE_BODY(object);
        anim->resource_index = resource_index;
        anim->transition = STRIP_SCROLL_STEADY;
        anim->display_y_delta = 0;
        anim->strip_scroll_step = 0x80;
    }
}
