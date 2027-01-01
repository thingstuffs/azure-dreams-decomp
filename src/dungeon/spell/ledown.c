/* LeDown sends a pulsing shot, draws rippling strips over the target and tries to halve its defense. */
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "dungeon/effect/sprite.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_flags.h"
#include "sdk/memory.h"
#include "sdk/abs.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "dungeon/spell/ledown.h"
#include "shared/object_flags.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "sdk/memory.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/mesh_callbacks_api.h"
#include "shared/monster_ids.h"
#include "town/player/overlay_height_data.h"

#define STRIP_SLOT_COUNT 8
#define WALL_AND_ROCK_SPECIES_COUNT 4
#define STRIP_MASK_GRID_SIDE 4
#define STRIP_MASK_SOLID 0xFFFF
#define STRIP_COMMAND_COUNT 2

void (*const ledown_entry)(TravelingSpellBody *, ObjectPosition *, SpriteFrameState *) = update_ledown_spell;

/* Unless a mirror catches it, tries to halve the target's current defense and reports the result. A higher level and
 * less luck help. */
void halve_actor_defense_unless_reflected(ActorRecord *entity, s32 chance, ActorRecord *caster) {
    s32 roll;
    s32 chance_value;
    s32 defense_loss;
    s32 roll_remainder;
    s32 passes_chance;

    if (try_reflect_spell_with_mirror(entity, ACTOR_ELEMENT_WATER, caster) != 0) {
        return;
    }

    roll = generate_random_value() & 0xffff;
    if (entity->creature.luck != 0) {
        roll_remainder = roll % entity->creature.luck;   /* Both remainder paths rejoin before the chance comparison. */
    } else {
        roll_remainder = 0;
    }

    /* At 255 the threshold is 8160. The remainder can be at most 254, so the roll always passes. */
    chance_value = chance & 0xff;
    passes_chance = roll_remainder < (chance_value << 5);
    if (!passes_chance) {
        if (chance_value != SPELL_VARIANT_MAGIC_BALL) {
            display_message_after_actor_name(entity, defense_halve_failed_message);
            create_actor_value_popup(POPUP_STAT_HALVED | POPUP_PALETTE_DAMAGE, entity, POPUP_LABEL_MISS,
                                     POPUP_SHRINK_OUT);
            return;
        }
    }

    if (entity->creature.current_defense >= 2) {
        u8 *text_cursor;
        s32 format_code;
        u8 *message_start;

        /* Round the reduction up so the remaining defense rounds down. */
        defense_loss = (entity->creature.current_defense + 1) >> 1;
        entity->creature.current_defense -= defense_loss;

        text_cursor = get_unused_text_buffer();
        format_code = SCRIPT_OP_CLEAR_TEXT_WINDOW;
        message_start = text_cursor;
        text_cursor = write_text_byte_and_advance(format_code, message_start);
        text_cursor = append_entity_display_text(entity, text_cursor);
        text_cursor = expand_text_control_codes(defense_halved_message, text_cursor);
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        create_actor_value_popup(POPUP_STAT_HALVED | POPUP_PALETTE_DAMAGE, entity, defense_loss, POPUP_SHRINK_OUT);   /* The original shares the result popup call with the unchanged-value path. */
        return;
    }

    display_message_after_actor_name(entity, defense_halve_failed_message);
    create_actor_value_popup(POPUP_STAT_HALVED | POPUP_PALETTE_DAMAGE, entity, POPUP_LABEL_MISS, POPUP_SHRINK_OUT);
}

/* Build eight rows of paired textured quads per sprite part and link each packet at the head of the ordering-table
 * entry. */
void build_textured_sprite_strips(u16 screen_pos[2], TravelingSpriteEffectBody *effect, u32 *ordering_table,
                                  s32 emit_priority) {
    u16 saved_draw_mode;
    ObjectPosition *callback_position;
    SpriteQuadPacket *row_quad;
    GpuContext *render_state;
    s16 strip_bottom;
    SpritePartCallback draw_callback;
    SpriteQuadPacket *first_quad;
    PriorityAndQuad *priority_packet;
    SpriteQuadPacket *packet;
    s32 row_v_offset;
    s32 wrapped_v_offset;
    s32 row_index;
    SpriteFrameState *frame;
    SpritePartCommand *part;
    MATRIX *view_matrix;
    SpriteQuadScratch *scratch;
    GameWork *game_work;

    frame = NODE_HEADER(effect)->sprite;
    game_work = &g_game_work;
    callback_position = NODE_HEADER(effect)->position;
    render_state = game_work->draw_buffer;
    part = frame->source;
    scratch = SPRITE_SCRATCH;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    packet = render_state->packetCursor;
    priority_packet = render_state->packetCursor;
    scratch->ordering_table = ordering_table;
    scratch->sort_depth = 0;
    scratch->screen_origin.point.x = screen_pos[0] - SPRITE_GEOM_OFFSET_X;
    scratch->screen_origin.point.y = screen_pos[1] - SPRITE_GEOM_OFFSET_Y;
    saved_draw_mode = emit_priority;
    if ((emit_priority << 16) != 0) {
        SetPriority(&priority_packet->priority, 0, 0);
        addPrim(scratch->ordering_table, &priority_packet->priority);
        packet = &priority_packet->quad;
    }
    view_matrix = &effect_view_matrix;
    view_matrix->t[2] = game_work->view.projection_distance;
    PushMatrix();
    scratch->input.vx = game_work->view.camera_rotation.parts.camera_rotation_x;
    scratch->input.vy = game_work->view.camera_rotation.parts.camera_rotation_y;
    scratch->input.vz = game_work->view.camera_rotation.parts.viewAngle;
    scratch->angles.vx = frame->angle_x;
    scratch->angles.vz = frame->angle_z - scratch->input.vy;
    scratch->angles.vy = (((scratch->input.vz + ANGLE_STEP / 2) & (ANGLE_STEP - 1)) - ANGLE_STEP / 2) + frame->angle_y;
    scratch->extent_x = scratch->matrix_D0.t[0] = frame->offset_x;
    scratch->extent_y = scratch->matrix_D0.t[1] = frame->offset_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    scratch->input.vx = frame->scale_x;
    scratch->input.vy = frame->scale_y;
    scratch->input.vz = ONE;
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    scratch->sprite_flags = frame->flags;
    for (;;) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            s16 edge_x;
            s16 edge_y;

            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                edge_x = -part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
                edge_x -= scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
            } else {
                edge_x = part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
                edge_x += scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
            }
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                edge_y = -part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
                edge_y -= scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;
            } else {
                edge_y = part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
                edge_y += scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;
            }
            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                          &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                          &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                          &scratch->depth_cue, &scratch->gte_flag);
            packet->xy0.parts.x = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
            packet->xy0.parts.y = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
            packet->xy1.parts.x = (scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x);
            packet->xy1.parts.y = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
            packet->xy2.parts.x = (scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x);
            packet->xy2.parts.y = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
            packet->xy3.parts.x = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
            packet->xy3.parts.y = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
            packet->tag.len = GPU_POLY_FT4_LENGTH;
            scratch->uv_u_extent += scratch->uv_u_start - 1;
            if (scratch->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start - 1;
            if (scratch->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
            scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
            if (frame->clut != 0) {
                if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                    packet->tex0.halves.attr = frame->clut;
                } else {
                    packet->tex0.halves.attr = frame->clut + part->clut;
                }
            } else {
                packet->tex0.halves.attr = part->clut;
            }
            packet->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
            packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
            if (frame->tpage_abr != 0) {
                packet->tex1.halves.attr = frame->tpage_abr + (part->tpage & ~BLEND_MASK);
            } else {
                packet->tex1.halves.attr = part->tpage;
            }
            packet->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
            packet->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;
            if (packet->xy0.parts.x > packet->xy3.parts.x) {
                packet->tex1.bytes.u = packet->tex3.bytes.u--;
            }
            if (packet->xy0.parts.y > packet->xy3.parts.y) {
                packet->tex2.bytes.v = packet->tex3.bytes.v--;
            }
            frame->color.c.cd = part->code;
            if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                if (scratch->sprite_flags & SPRITE_SEMI_TRANS) {
                    frame->color.c.cd |= GPU_CODE_SEMI_TRANS;
                } else {
                    frame->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
                }
            }
            first_quad = packet;
            packet->color.word = frame->color.word;
            effect->strip_top = packet->xy0.parts.y;
            strip_bottom = packet->xy0.parts.y + effect->slot_offset[0];
            packet->xy3.parts.y = strip_bottom;
            packet->xy2.parts.y = strip_bottom;
            addPrim(scratch->ordering_table, packet);
            packet++;
            packet->tag.len = GPU_POLY_FT4_LENGTH;

            *packet = *first_quad;
            row_index = 1;
            wrapped_v_offset = -48;
            packet->xy0.parts.x += 64;
            packet->xy1.parts.x += 64;
            packet->xy2.parts.x += 64;
            packet->xy3.parts.x += 64;
            addPrim(scratch->ordering_table, packet);
            packet++;
            do {
                packet->tag.len = GPU_POLY_FT4_LENGTH;
                *packet = *first_quad;
                packet->xy0.parts.y = effect->strip_top + effect->slot_offset[row_index - 1];
                packet->xy1.parts.y = effect->strip_top + effect->slot_offset[row_index - 1];
                packet->xy2.parts.y = effect->strip_top + effect->slot_offset[row_index];
                packet->xy3.parts.y = effect->strip_top + effect->slot_offset[row_index];
                row_v_offset = row_index * 16;
                if (row_index < 4) {
                    packet->tex0.bytes.v += row_v_offset;
                    packet->tex1.bytes.v += row_v_offset;
                    packet->tex2.bytes.v += row_v_offset;
                    packet->tex3.bytes.v += row_v_offset;
                } else {
                    packet->tex0.bytes.v += wrapped_v_offset;
                    packet->tex1.bytes.v += wrapped_v_offset;
                    packet->tex2.bytes.v += wrapped_v_offset;
                    packet->tex3.bytes.v += wrapped_v_offset;
                }
                row_quad = packet;
                addPrim(scratch->ordering_table, packet);
                packet++;
                packet->tag.len = GPU_POLY_FT4_LENGTH;
                *packet = *row_quad;
                wrapped_v_offset += 16;
                row_index += 1;
                packet->xy0.parts.x += 64;
                packet->xy1.parts.x += 64;
                packet->xy2.parts.x += 64;
                packet->xy3.parts.x += 64;
                addPrim(scratch->ordering_table, packet);
                packet++;
            } while (row_index < STRIP_SLOT_COUNT);
        } else {
            draw_callback = part->data.callback;
            if (draw_callback != NULL) {
                packet = draw_callback(effect, callback_position, frame, part, packet);
            }
        }
        if ((s8)part->flags < 0) {
            break;
        }
        part++;
    }
    priority_packet = (PriorityAndQuad *)packet;
    if ((saved_draw_mode << 16) != 0) {
        SetPriority(&priority_packet->priority, 0, 1);
        addPrim(scratch->ordering_table, &priority_packet->priority);
        packet = &priority_packet->quad;
    }
    PopMatrix();
    game_work->draw_buffer->packetCursor = packet;
}

/*
 * Draws at a page-adjusted position with clipping commands and an optional black rectangle.
 * Keeping the page pointer live across setup and spelling the sign extension as one expression
 * reproduce the retail allocation and call-argument order.
 *
 * The caller gives VRAM x and y. Subtract the draw page's top row from y.
 *
 * Clip/fill rectangle: origin, then the size word copied verbatim.
 *
 * Link packet: tag word (next address + length), then payload.
 */
void draw_clipped_sprite_strips(TravelingSpriteEffectBody *draw_data, RECT *clip_rect, StripScreenPoint *screen_pos,
                                u16 clear_rect, s16 draw_mode) {
    u16 draw_pos[2];
    s32 y;
    GpuContext *context = g_game_work.draw_buffer;
    GameWork *work;
    DR_AREA *clip_packet = context->packetCursor;
    s16 second_buffer = context != upper_draw_context;
    u32 *order_table;

    context->packetCursor = clip_packet + 1;
    work = &g_game_work;
    SetDrawArea(clip_packet, &g_game_work.draw_buffer->draw.clip);
    addPrim(&context->orderTag[GPU_ORDER_BEFORE_SCENE], clip_packet);

    draw_pos[0] = screen_pos->x;
    y = screen_pos->y;
    order_table = &context->orderTag[GPU_ORDER_BEFORE_SCENE];
    if (second_buffer) {
        y -= OVERLAY_BUFFER_HEIGHT;
    }
    draw_pos[1] = y;
    build_textured_sprite_strips(draw_pos, draw_data, order_table, draw_mode);

    if (clear_rect != 0) {
        SpriteClipFillPacket *fill_packet = g_game_work.draw_buffer->packetCursor;

        g_game_work.draw_buffer->packetCursor = fill_packet + 1;
        fill_packet->command = 0x60000000;
        fill_packet->tag.len = GPU_TILE_LENGTH;
        fill_packet->xy.parts.x = clip_rect->x;
        y = clip_rect->y;
        if (second_buffer) {
            y -= OVERLAY_BUFFER_HEIGHT;
        }
        fill_packet->xy.parts.y = y;
        fill_packet->size = ((GpuRectBuffer *)clip_rect)->words[1];
        addPrim(order_table, fill_packet);
    }

    clip_packet = work->draw_buffer->packetCursor;
    work->draw_buffer->packetCursor = clip_packet + 1;
    SetDrawArea(clip_packet, clip_rect);
    addPrim(order_table, clip_packet);
}

/* Projects each linked point and queues a brightness-scaled shaded tile
 * followed by a draw-mode packet for it. */
s32 draw_linked_brightness_points(PointRecord *first_point, ObjectPosition *first_position,
                                  SpriteFrameState *unused_sprite) {
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy,
                                           &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color;

            tile->color.c.r = tile->color.c.r * point->brightness / 256;

            tile->color.c.g = tile->color.c.g * point->brightness / 256;

            tile->color.c.b = tile->color.c.b * point->brightness / 256;

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, draw_page, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != NULL) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    final_render_ctx = render_state->draw_buffer;
    final_render_ctx->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Probe two units down and sink if above the returned height. Subtract eight brightness units and remove the point
 * at zero or below. */
void fall_and_fade_strip_point(PointRecord *point, ObjectPosition *position) {
    u16 x;
    u16 y;
    u16 z;
    u16 probe_z;
    s32 height_limit;
    s32 random_value;

    z = position->z.w.i;
    x = position->x.w.i;
    y = position->y.w.i;
    probe_z = z + 2;
    traveling_strip_effect_updated[0] = 1;
    height_limit = sample_terrain_surface_height(x, y, probe_z);
    if (position->z.w.i < height_limit) {
        random_value = rand();
        position->z.v += 0x20000 + (random_value & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Creates a fading point near the parent, at the given offset plus -16 to 15 on each axis; it moves toward the
 * ground. */
void spawn_falling_strip_point(ObjectNodeHeader *parent, s16 direction, s32 point_color, s16 brightness, s16 offset_x,
                               s16 offset_y, s16 offset_z) {
    u32 color = point_color;
    ObjectNodeHeader *spawned;
    PointRecord *point;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    /* the parent's next slot is the list head the new node links behind */
    spawned = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != NULL) {
        spawned->update_callback = fall_and_fade_strip_point;
        jitter_x = rand() & 0x1F;
        position_x = parent->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 16;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = parent->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 16;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = parent->position->z.w.i;
        point = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 16;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        point->direction = direction;
        point->brightness = brightness;
        register_node(spawned, draw_linked_brightness_points);
        point->color = color;
    }
}

   /* Moves the eight edges of the strips in sine waves around their spacing of 16; when the timer ends, removes the
    * effect. */
void wobble_sprite_strip_offsets(TravelingSpriteEffectBody *anim_state) {
    s16 next_phase;
    s32 slot_index;
    u16 ticks_left;
    u16 phase;
    s32 offset;
    s32 offset_delta;

    ticks_left = anim_state->timer;
    traveling_strip_effect_updated[0] = 1;
    anim_state->timer = ticks_left - 1;
    for (slot_index = 1; slot_index < 9; slot_index++) {
        anim_state->slot_offset[slot_index - 1] = slot_index * 0x10;
    }

    slot_index = 1;
    while (slot_index < 9) {
        offset_delta = rsin(anim_state->slot_phase[slot_index - 1]) >> 9;
        offset = anim_state->slot_offset[slot_index - 1];
        phase = anim_state->slot_phase[slot_index - 1];
        offset += offset_delta;
        next_phase = phase + 0x50;
        anim_state->slot_phase[slot_index - 1] = next_phase;
        anim_state->slot_offset[slot_index - 1] = offset;
        if (next_phase >= 0x1001) {
            s16 wrapped_phase;

            wrapped_phase = phase - 0xFB0;
            anim_state->slot_phase[slot_index - 1] = wrapped_phase;
        }
        slot_index += 1;
    }

    if (anim_state->timer <= 0) {
        NODE_MARK_REMOVE(anim_state);
    }
}

/* Counts the mask's timer down and removes the node when it reaches zero. */
void tick_strip_effect_countdown(TravelingSpriteEffectBody *mask_child) {
    s16 counter;

    counter = mask_child->timer;
    traveling_strip_effect_updated[0] = 1;
    counter--;
    mask_child->timer = counter;
    if (counter <= 0) {
        NODE_MARK_REMOVE(mask_child);
    }
}

/* Updates a timed brightness pulse and clears the linked object flag on completion. */
void update_effect_brightness_pulse(TravelingSpriteEffectBody *effect, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    ActorRecord *target;
    SpriteFrameState *linked_sprite;
    s16 timer;
    s32 intensity;
    s32 global_flags;
    u16 linked_flags;

    target = effect->target;
    traveling_strip_effect_updated[0] = 1;
    if (target->creature.species >= MONSTER_WALL_OF_FIRE && target->creature.species <= MONSTER_ROCK) {
        NODE_MARK_REMOVE(effect);
        return;
    }

    effect->timer -= 1;
    linked_sprite = NODE_HEADER(effect->target)->sprite;
    sprite->flags &= ~SPRITE_HIDDEN;
    linked_sprite->flags |= SPRITE_HIDDEN;

    timer = effect->timer;
    if (timer < 20) {
        intensity = ((20 - timer) * 96) / 20 + 32;
        sprite->color.c.r = intensity;
        sprite->color.c.g = intensity;
        sprite->color.c.b = intensity;
    } else if (timer < 40) {
        intensity = ((timer - 20) * 96) / 20 + 32;
        sprite->color.c.r = intensity;
        sprite->color.c.g = intensity;
        sprite->color.c.b = intensity;
    }

    if (effect->timer <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags = object_flag_block.flags;
        linked_flags = linked_sprite->flags;
        global_flags |= OBJECT_REMOVE_PENDING;
        linked_flags &= ~SPRITE_HIDDEN;
        object_flag_block.flags = global_flags;
        linked_sprite->flags = linked_flags;
    }
}

/* Builds an inverted pixel mask and updates a timed fade effect. */
void update_inverted_mask_strip_effect(TravelingSpriteEffectBody *body, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    RECT image_rect = { 832, 256, 96, 84 };
    RECT mask_rect = { 832, 340, 4, 4 };
    StripScreenPoint center;
    s32 column;
    s32 row;
    s32 i;
    s32 width;
    s32 state;
    u16 *pixel;

    state = body->state;
    traveling_strip_effect_updated[0] = 1;
    switch (state) {
    case STRIP_MASK_INVERT:
        for (column = 0; column < STRIP_MASK_GRID_SIDE; column++) {
            for (row = 0; row < STRIP_MASK_GRID_SIDE; row++) {
                mask_rect.x = column * FADE_TILE_WIDTH + 832;
                mask_rect.y = row * FADE_TILE_HEIGHT + 340;
                mask_rect.w = FADE_TILE_WIDTH;
                mask_rect.h = FADE_TILE_HEIGHT;
                StoreImage(&mask_rect, (u32 *)strip_mask_pixels);
                while (DrawSync(GPU_SYNC_POLL) != 0) {
                }
                pixel = strip_mask_pixels;
                for (i = 0; i < FADE_TILE_WIDTH * FADE_TILE_HEIGHT; i++, pixel++) {
                    if (*pixel == FADE_MASK_CLEAR) {
                        *pixel = STRIP_MASK_SOLID;
                    } else {
                        *pixel = FADE_MASK_CLEAR;
                    }
                }
                LoadImage(&mask_rect, (u32 *)strip_mask_pixels);
            }
        }
        body->state++;
        sprite->flags &= ~SPRITE_HIDDEN;
        /* fallthrough */
    case STRIP_MASK_DRAW:
        mask_rect.x = 832;
        mask_rect.y = 256;
        width = 96;
        mask_rect.w = width;
        mask_rect.h = 84;
        center.x = 880;
        center.y = 328;
        draw_transformed_sprite_with_clip_rect(body->mask_child, &mask_rect, &center, CLIP_KEEP_BACKGROUND,
                                               CLIP_SET_PRIORITY);
        image_rect.x = 832;
        image_rect.y = 256;
        image_rect.w = 96;
        image_rect.h = 84;
        center.x = 880;
        center.y = 298;
        draw_clipped_sprite_strips(body->strip_child, &image_rect, &center, 1, CLIP_SET_PRIORITY);
        if (body->timer < 21) {
            sprite->color.c.b = (body->timer << 7) / 20;
            sprite->color.c.g = (body->timer << 7) / 20;
            sprite->color.c.r = (body->timer << 7) / 20;
        }
        if (body->timer >= 81) {
            sprite->color.c.b = ((100 - body->timer) << 7) / 20;
            sprite->color.c.g = ((100 - body->timer) << 7) / 20;
            sprite->color.c.r = ((100 - body->timer) << 7) / 20;
        }
        if (++body->timer >= 101) {
            body->timer = 0;
            body->state++;
            body->parent->burst_done = 1;
            NODE_MARK_REMOVE(body);
        }
        break;
    }
    if (body->target->creature.species >= MONSTER_WALL_OF_FIRE && body->target->creature.species <= MONSTER_ROCK) {
        sprite->flags |= SPRITE_HIDDEN;
    }
}

static __inline__ void pulse_ledown_sprite(TravelingSpellBody *effect, SpriteFrameState *sprite) {
    if (effect->shrinking == PULSE_EXPAND) {
        sprite->scale_x += effect->pulse_step;
        sprite->scale_y += effect->pulse_step;
    } else {
        sprite->scale_x -= effect->pulse_step;
        sprite->scale_y -= effect->pulse_step;
    }
    if (++effect->pulse_ticks >= effect->pulse_half_period) {
        effect->pulse_ticks = 0;
        effect->shrinking ^= PULSE_SHRINK;
    }
}

/* Runs a spell that flies to the target, holds it still during the strip effect, then tries to halve its defense and
 * releases it. */
void update_ledown_spell(TravelingSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner = effect->effect.caster;
    SpritePartTexture *source_part;
    s32 part_tpage;
    SpriteFrameState *target_render;
    SVECTOR attachment;
    RECT clip = { 832, 256, 96, 84 };
    StripScreenPoint destination;
    s16 direction_steps_table[DIRECTION_COUNT][2] = SPELL_HALF_TILE_STEPS;
    s32 index;
    s32 over_gap;
    s32 chance;
    s32 random_bits;
    s32 state;
    u8 kind_or_shade;

    ObjectNodeHeader *owner_object;
    ObjectPosition *owner_motion;
    u16 owner_z;
    ActorRecord *aim_target;
    u16 end_previous_angle;
    u16 end_angle;
    u16 previous_angle;
    u16 angle;
    state = effect->effect.phase;
    owner_object = NODE_HEADER(owner);
    owner_motion = owner_object->position;

    switch (state) {
        ObjectPosition *target_motion_m;
    case PULSING_SPELL_BEGIN: {
        s16 facing;

        sprite->color.word = COLOR_NEUTRAL;
        effect->part = traveling_strip_main_command;
        sprite->source = &effect->part;
        facing = owner->creature.facing;
        traveling_strip_effect_updated[0] = 1;
        effect->direction = FACING_DIRECTION(facing);
        effect->effect.phase++;
    }
    /* fallthrough */
    case PULSING_SPELL_AIM:
        if (get_sprite_attachment_vector(owner_object->sprite->source,
                                         owner_object->sprite,
                                         &attachment, 0) == NULL) {
            if ((owner_object->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                return;
            }
        }

        position->x.w.i = owner_motion->x.w.i;
        position->y.w.i = owner_motion->y.w.i;
        owner_z = owner_motion->z.w.i;
        position->z.w.i = owner_z;
        if ((owner_object->sprite->flags & SPRITE_OFFSCREEN) == 0) {
            position->x.w.i += attachment.vx;
            position->y.w.i += attachment.vy;
            position->z.w.i += attachment.vz;
        } else {
            position->z.w.i = owner_z - 64;
        }
        if ((*effect->effect.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        if ((effect->flags & PULSING_SPRITE_REGISTERED) == 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->flags |= PULSING_SPRITE_REGISTERED;
        }
        aim_target = owner->creature.target;
        if (aim_target != NULL) {
            SpriteFrameState *caster_render;
            s32 aim_lift;

            target_motion_m = NODE_HEADER(aim_target)->position;
            kind_or_shade = aim_target->creature.species;
            aim_lift = entity_height_offsets[kind_or_shade] + 64;
            effect->target_height = target_motion_m->z.w.i - aim_lift;
            caster_render = NODE_HEADER(owner)->sprite;
            effect->next_tile_x = caster_render->tile_x +
                                  dir_step_x[effect->direction];
            effect->next_tile_y = caster_render->tile_y +
                                  dir_step_y[effect->direction];

            effect->flight_ticks = abs(owner->creature.target_tile_x != caster_render->tile_x
                                           ? owner->creature.target_tile_x - caster_render->tile_x
                                           : owner->creature.target_tile_y - caster_render->tile_y) *
                                       2 -
                                   1;
        } else {
            u16 caster_floor_z = owner->creature.ground_height;

            effect->flight_ticks = 32;
            effect->target_height = caster_floor_z - 80;
        }
        position->velocity_x.v = direction_steps_table[effect->direction][0] << 16;
        position->velocity_y.v = direction_steps_table[effect->direction][1] << 16;
        position->velocity_z.v =
            ((effect->target_height << 16) - position->z.v) /
            effect->flight_ticks;
        effect->timer = 0;
        effect->shrinking = PULSE_EXPAND;
        effect->pulse_ticks = 0;
        effect->pulse_half_period = 5;
        effect->pulse_step = 200;
        effect->effect.phase++;
        effect->initial_ticks = effect->flight_ticks;
        effect->ticks_squared =
            effect->flight_ticks * effect->flight_ticks;
        return;

    case PULSING_SPELL_TRAVEL:
        for (index = 0; index < 4; index++) {
            random_bits = rand();
            spawn_falling_strip_point(NODE_HEADER(effect), effect->direction, POINT_TRAIL_BLUE,
                                      (random_bits & 0xFF) | 0x80, 0, 0, 0);
        }
        over_gap = is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
                                                    position->z.w.i, owner->creature.target);
        if (over_gap != 0) {
            effect->effect.phase = PULSING_SPELL_END;
            effect->timer = 0;
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            return;
        }
        previous_angle = sprite->angle_z;
        angle = previous_angle + 0x190;
        sprite->angle_z = angle;
        if (angle > ANGLE_FULL_TURN) {
            sprite->angle_z = previous_angle + 0x190 - ANGLE_FULL_TURN;
        }
        pulse_ledown_sprite(effect, sprite);
        if (--effect->flight_ticks <= 0) {
            if (owner->creature.target != NULL) {
                ActorRecord *current_target;

                effect->effect.phase = PULSING_SPELL_IMPACT_DELAY;
                effect->timer = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                current_target = owner->creature.target;
                kind_or_shade = current_target->creature.species;
                target_render = NODE_HEADER(current_target)->sprite;
                if ((u32)(kind_or_shade - MONSTER_WALL_OF_FIRE) >= WALL_AND_ROCK_SPECIES_COUNT) {
                    target_render->flags |= SPRITE_ANIM_PAUSED;
                    owner->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                }

                target_motion_m = NODE_HEADER(owner->creature.target)->position;
                position->x.w.i = target_motion_m->x.w.i;
                position->y.w.i = target_motion_m->y.w.i;
                position->z.w.i = effect->target_height;
                return;
            }
            effect->effect.phase = PULSING_SPELL_END;
            effect->timer = 0;
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            return;
        }

        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        return;

    case PULSING_SPELL_IMPACT_DELAY: {
        s16 frame;
        ObjectNodeHeader *mask_node;
        ObjectNodeHeader *pulse_node;
        ObjectNodeHeader *strip_node;
        ObjectNodeHeader *control_effect;
        TravelingSpriteEffectBody *child_data;
        SpriteFrameState *child_render;
        ObjectPosition *child_motion;

        previous_angle = sprite->angle_z;
        angle = previous_angle + 0x190;
        sprite->angle_z = angle;
        if (angle > ANGLE_FULL_TURN) {
            sprite->angle_z = previous_angle + 0x190 - ANGLE_FULL_TURN;
        }
        pulse_ledown_sprite(effect, sprite);

        effect->timer++;
        frame = effect->timer;
        if (frame == 1) {
            s32 second_width;
            u16 second_y;
            u16 second_dest_y;
            u16 first_y;
            u16 first_width;
            s32 dest_x;
            s32 rect_height;
            s32 rect_x;

            rect_x = 832;
            clip.x = rect_x;
            first_y = 340;
            clip.y = first_y;
            first_width = 96;
            rect_height = 84;
            dest_x = 880;
            clip.w = first_width;

            clip.h = rect_height;
            destination.x = dest_x;
            destination.y = 410;
            draw_transformed_sprite_with_clip_rect(owner->creature.target, &clip,
                                                   &destination, CLIP_CLEAR_BACKGROUND, frame);
            clip.x = rect_x;
            second_y = 424;
            clip.y = second_y;
            second_width = 96;
            clip.w = second_width;
            second_dest_y = 495;
            clip.h = rect_height;
            destination.x = dest_x;
            destination.y = second_dest_y;
            draw_transformed_sprite_with_clip_rect(owner->creature.target, &clip,
                                                   &destination, CLIP_CLEAR_BACKGROUND, frame);
        }
        if ((s16)effect->timer != 4) {
            return;
        }

        mask_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (mask_node != NULL) {
            u8 target_height;

            child_data = NODE_BODY(mask_node);
            child_data->timer = 120;
            mask_node->update_callback = tick_strip_effect_countdown;
            register_node(mask_node, project_sprite_chain);
            child_render = mask_node->sprite;

            child_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_render->tpage_abr = BLEND_SUBTRACT;
            child_render->depth_bias = 0;
            child_render->flags |= SPRITE_HIDDEN;
            child_motion = mask_node->position;
            child_data->reserved_0A = 0;
            child_data->reserved_0C = 0;

            target_motion_m = NODE_HEADER(owner->creature.target)->position;
            child_motion->x.v = target_motion_m->x.v;
            child_motion->y.v = target_motion_m->y.v;
            child_motion->z.v = target_motion_m->z.v;
            child_render = mask_node->sprite;
            child_render->scale_x = 4100;
            child_render->scale_y = 4100;
            target_height = entity_height_offsets[owner->creature.target->creature.species];

            child_render->color.c.r = child_render->color.c.g = child_render->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_render->offset_y = (-target_height) / 2;
            child_data->parts[0] = traveling_strip_mask_command;
            child_render->source = child_data->parts;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, 832, 340);
            source_part = child_render->source;
            source_part->tpage = part_tpage;
        }
        pulse_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (pulse_node != NULL) {
            child_data = NODE_BODY(pulse_node);
            child_data->timer = 140;
            pulse_node->update_callback = update_effect_brightness_pulse;
            register_node(pulse_node, project_sprite_chain);
            child_render = pulse_node->sprite;
            child_render->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            child_render->tpage_abr = BLEND_ADD;
            child_render->flags |= SPRITE_HIDDEN;
            child_data->owner = owner;
            child_data->target = owner->creature.target;
            child_data->parent = effect;
            child_render->depth_bias = 0;
            child_motion = pulse_node->position;
            child_data->reserved_0A = 0;
            child_data->reserved_0C = 0;

            target_motion_m = NODE_HEADER(owner->creature.target)->position;
            child_motion->x.v = target_motion_m->x.v;
            child_motion->y.v = target_motion_m->y.v;
            child_motion->z.v = target_motion_m->z.v;
            child_render = pulse_node->sprite;
            child_render->scale_x = child_render->scale_y = ONE;
            child_render->color.c.r = child_render->color.c.g = child_render->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_data->parts[0] = traveling_strip_pulse_command;
            child_render->source = child_data->parts;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, 832, 424);
            source_part = child_render->source;
            source_part->tpage = part_tpage;
        }
        strip_node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (strip_node != NULL) {
            SpritePartTexture *descriptor_src;

            child_data = NODE_BODY(strip_node);
            child_data->timer = 120;
            strip_node->update_callback = wobble_sprite_strip_offsets;
            register_node(strip_node, project_sprite_chain);
            child_render = strip_node->sprite;

            child_render->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            child_render->tpage_abr = BLEND_ADD;
            child_render->depth_bias = 0;
            child_render->flags |= SPRITE_HIDDEN;
            child_motion = strip_node->position;
            child_data->reserved_0A = 0;
            child_data->reserved_0C = 0;
            index = 0;

            target_motion_m = NODE_HEADER(owner->creature.target)->position;
            child_motion->x.v = target_motion_m->x.v;
            child_motion->y.v = target_motion_m->y.v;
            child_motion->z.v = target_motion_m->z.v;
            child_render = strip_node->sprite;
            child_render->scale_x = ONE;
            child_render->scale_y = ONE;
            child_render->color.c.r = child_render->color.c.g = child_render->color.c.b = COLOR_NEUTRAL_LEVEL;
            descriptor_src = traveling_strip_animation_slot_commands;

            do {
                child_data->parts[index] = *descriptor_src;
                descriptor_src++;
                index++;
            } while (index < STRIP_COMMAND_COUNT);
            for (index = 1; index < 9; index++) {
                child_data->slot_phase[index - 1] = index * ANGLE_STEP;
            }
            child_render->source = child_data->parts;
        }
        control_effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (control_effect != NULL) {

            child_data = NODE_BODY(control_effect);
            child_data->owner = owner;
            child_data->target = owner->creature.target;
            child_data->mask_child = NODE_BODY(mask_node);
            child_data->strip_child = NODE_BODY(strip_node);
            child_data->pulse_child = NODE_BODY(pulse_node);
            child_data->parent = effect;
            control_effect->update_callback = update_inverted_mask_strip_effect;
            register_node(control_effect, project_sprite_chain);
            child_render = control_effect->sprite;

            child_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_render->tpage_abr = BLEND_ADD;
            child_render->depth_bias = 0;
            child_render->flags |= SPRITE_HIDDEN;
            child_motion = control_effect->position;
            child_data->reserved_0A = 0;
            child_data->reserved_0C = 0;

            target_motion_m = NODE_HEADER(owner->creature.target)->position;
            child_motion->x.v = target_motion_m->x.v;
            child_motion->y.v = target_motion_m->y.v;
            child_motion->z.v = target_motion_m->z.v;
            child_render = control_effect->sprite;
            child_render->scale_x = child_render->scale_y = ONE;
            child_render->color.c.r = child_render->color.c.g = child_render->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_data->parts[0] = traveling_strip_control_command;
            child_render->source = child_data->parts;
        }
        if ((s16)effect->timer == 4) {
            effect->effect.phase = LEDOWN_PHASE_SPIN;
            effect->timer = 0;
            effect->burst_done = 0;
            return;
        }
        return;
    }

    case LEDOWN_PHASE_SPIN:
        effect->timer++;
        /* The five empty iterations also occur in the pulsing orb spell. */
        for (index = 0; index < 5; index++) {
        }
        end_previous_angle = sprite->angle_z;
        end_angle = end_previous_angle + 0x190;
        sprite->angle_z = end_angle;
        if (end_angle > ANGLE_FULL_TURN) {
            sprite->angle_z = end_previous_angle + 0x190 - ANGLE_FULL_TURN;
        }
        pulse_ledown_sprite(effect, sprite);
        if (effect->timer >= 11 && effect->timer <= 30) {
            kind_or_shade = sprite->color.c.b - 3;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = kind_or_shade;
        }
        if ((s16)effect->timer >= 100 && sprite->color.c.r >= 6) {
            kind_or_shade = sprite->color.c.b - 4;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = kind_or_shade;
        }
        if ((s16)effect->timer >= 120) {
            effect->timer = 0;
            effect->effect.phase++;
        }
        return;

    case PULSING_SPELL_WAIT_BURST:
        if (effect->burst_done == 0) {
            return;
        }
        chance = SPELL_VARIANT_MAGIC_BALL;
        if (current_spell_effect_variant != chance) {
            chance = effect->effect.variant;
        }
        halve_actor_defense_unless_reflected(owner->creature.target, chance, owner);

        effect->timer = 0;
        effect->effect.phase++;
        return;

    case PULSING_SPELL_DELAY:
        effect->timer++;
        if ((s16)effect->timer < 11) {
            return;
        }
        target_render = NODE_HEADER(owner->creature.target)->sprite;
        target_render->flags &= ~SPRITE_ANIM_PAUSED;
        owner->creature.target->creature.property_flags &= ~ACTOR_MOTION_HELD;
        owner->creature.target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        target_render->color.c.r = target_render->color.c.g = target_render->color.c.b = COLOR_NEUTRAL_LEVEL;
        effect->effect.phase = PULSING_SPELL_END;
        effect->timer = 30;
        return;

    case PULSING_SPELL_END: {
        s32 active_flag;
        u16 previous_timer = effect->timer;
        s16 timer = previous_timer + 1;

        effect->timer = timer;
        if (timer < 31) {
            return;
        }
        active_flag = traveling_strip_effect_updated[0];

        effect->timer = previous_timer;
        if (active_flag == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(effect);
        } else {
            traveling_strip_effect_updated[0] = 0;
        }
        return;
    }

    case 7:
    default:
        return;
    }
}
