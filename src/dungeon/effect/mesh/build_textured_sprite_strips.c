#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "dungeon/effect/sprite.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_flags.h"
#include "sdk/memory.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Textured strip rendering, shaded particles, timed fades, and a traveling effect sequence. */
#include "shared/object_node.h"
#include "dungeon/effect/mesh/build_textured_sprite_strips.h"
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
void (*const dungeon_1924800_entry)(TravelingSpellBody *, ObjectPosition *, SpriteFrameState *) = update_ledown_spell;


/* Apply a chance-based effect that halves the target actor's current defense and reports the result. */
void try_halve_actor_defense(ActorRecord *entity, s32 chance, ActorRecord *caster) {
    s32 roll;
    s32 chance_value;
    s32 removed_count;
    s32 roll_remainder;
    s32 passes_chance;

    if (try_reflect_spell_with_mirror(entity, 2, caster) != 0) {
        return;
    }

    roll = generate_random_value() & 0xffff;
    if (entity->creature.luck != 0) {
        roll_remainder = roll % entity->creature.luck;   /* Both remainder paths rejoin before the chance comparison. */
    } else {
        roll_remainder = 0;
    }

    /* A chance byte of 255 bypasses the roll check. */
    chance_value = chance & 0xff;
    passes_chance = roll_remainder < (chance_value << 5);
    if (!passes_chance) {
        if (chance_value != 0xff) {
            display_message_after_actor_name(entity, defense_halve_failed_message);
            create_actor_value_popup(POPUP_STAT_HALVED | 3, entity, POPUP_LABEL_MISS, 1);
            return;
        }
    }

    if (entity->creature.current_defense >= 2) {
        void *message_arg;
        s32 format_code;
        void *result_arg;

        /* Round the reduction up so the remaining defense rounds down. */
        removed_count = (entity->creature.current_defense + 1) >> 1;
        entity->creature.current_defense -= removed_count;

        message_arg = get_unused_text_buffer();
        format_code = SCRIPT_OP_CLEAR_TEXT_WINDOW;
        result_arg = message_arg;
        message_arg = write_text_byte_and_advance(format_code, result_arg);
        message_arg = append_entity_display_text(entity, message_arg);
        message_arg = expand_text_control_codes(defense_halved_message, message_arg);
        clear_byte_and_advance(message_arg);
        display_text_with_fullwidth_adjustment(result_arg);
        create_actor_value_popup(POPUP_STAT_HALVED | 3, entity, removed_count, 1);   /* The original shares the result popup call with the unchanged-value path. */
        return;
    }

    display_message_after_actor_name(entity, defense_halve_failed_message);
    create_actor_value_popup(POPUP_STAT_HALVED | 3, entity, POPUP_LABEL_MISS, 1);
}


/* Build textured sprite strips and append their packets to the ordering table. */
void build_textured_sprite_strips(u16 screen_pos[2], TravelingSpriteEffectBody *sprite, u32 *ordering_table, s32 draw_mode) {
    s32 view_x;
    s32 view_y;
    s32 view_z;
    s32 pivot_x;
    s32 pivot_y;
    s32 scale_y;
    u16 saved_draw_mode;
    ObjectPosition *callback_position;
    s32 origin_byte;
    s32 restore_mode;
    s32 angle_bias;
    POLY_FT4 *row_quad;
    GpuContext *render_state;
    s16 strip_bottom;
    u16 base_tpage;
    SpritePartCallback draw_callback;
    POLY_FT4 *first_quad;
    PriorityAndQuad *change;
    POLY_FT4 *packet;
    s32 row_v_offset;
    s32 mode_bits;
    s32 wrapped_v_offset;
    s32 row_index;
    u16 angle_or_pivot;
    u32 clut_override;
    u16 tpage_offset;
    u8 prim_code;
    u8 right_u;
    u8 bottom_v;
    SpriteFrameState *frame;
    SpritePartCommand *part;
    MATRIX *view_matrix;
    s16 quad_words;
    s32 tail_value;
    s32 tail_uv;
    SpriteQuadScratch *scratch;
    GameWork *state_page;

    frame = NODE_HEADER(sprite)->sprite;
    state_page = &g_game_work;
    callback_position = NODE_HEADER(sprite)->position;
    render_state = state_page->draw_buffer;
    part = frame->source;
    scratch = SPRITE_SCRATCH;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    packet = render_state->packetCursor;
    change = render_state->packetCursor;
    scratch->ordering_table = ordering_table;
    scratch->sort_depth = 0;
    scratch->screen_origin.point.x = screen_pos[0] - 0xA0;
    scratch->screen_origin.point.y = screen_pos[1] - 0x78;
    saved_draw_mode = draw_mode;
    mode_bits = draw_mode << 0x10;
    if (mode_bits != 0) {
        SetPriority(&change->priority, 0, 0);
        addPrim(scratch->ordering_table, &change->priority);
        packet = &change->quad;
    }
    quad_words = 9;
    view_matrix = &effect_view_matrix;
    view_matrix->t[2] = state_page->view.projection_distance;
    PushMatrix();
    view_x = state_page->view.camera_rotation.parts.camera_rotation_x;
    view_y = state_page->view.camera_rotation.parts.camera_rotation_y;
    view_z = state_page->view.camera_rotation.parts.viewAngle;
    scratch->input.vx = view_x;
    scratch->input.vy = view_y;
    scratch->input.vz = view_z;
    scratch->angles.vx = frame->angle_x;
    scratch->angles.vz = frame->angle_z - scratch->input.vy;
    angle_or_pivot = (scratch->input.vz + 0x100) & 0x1FF;
    angle_bias = frame->angle_y - 0x100;
    scratch->angles.vy = angle_or_pivot + angle_bias;
    pivot_x = frame->offset_x;
    scratch->matrix_D0.t[0] = pivot_x;
    scratch->extent_x = pivot_x;
    pivot_y = frame->offset_y;
    scratch->matrix_D0.t[1] = pivot_y;
    scratch->extent_y = pivot_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    scratch->input.vx = frame->scale_x;
    scale_y = frame->scale_y;
    scratch->input.vz = 0x1000;
    scratch->input.vy = scale_y;
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    scratch->sprite_flags = frame->flags;
    for (;;) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            s16 edge_x;
            s16 edge_y;
            s32 clut_value;
            u16 tpage_value;

            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;
            if ((part->flags ^ scratch->sprite_flags) & 1) {
                edge_x = -part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
                edge_x -= scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
            } else {
                edge_x = part->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
                edge_x +=  scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
            }
            if ((part->flags ^ scratch->sprite_flags) & 2) {
                edge_y = -part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
                edge_y -= scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;
            } else {
                edge_y = part->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
                edge_y +=  scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;
            }
            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                &scratch->depth_cue, &scratch->gte_flag);
            packet->x0 = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
            packet->y0 = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
            packet->x1 = (scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x);
            packet->y1 = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
            packet->x2 = (scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x);
            packet->y2 = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
            packet->x3 = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
            packet->y3 = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
            setlen(packet, quad_words);
            scratch->uv_u_extent += scratch->uv_u_start - 1;
            if (scratch->uv_u_extent & 0x100) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start - 1;
            if (scratch->uv_v_extent & 0x100) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_extent <<= 8;
            scratch->uv_v_start <<= 8;
            clut_override = frame->clut;

            if (clut_override != 0) {
                if (scratch->sprite_flags & 0x100) {
                    packet->clut = clut_override;
                } else {
                    clut_value = clut_override + part->clut;
                    packet->clut = clut_value;
                }
            } else {
                clut_value = part->clut;
                packet->clut = clut_value;
            }
            *(u16 *)&packet->u0 = scratch->uv_v_start + scratch->uv_u_start; /* BYTES: Separate U and V stores change the texture setup. */
            *(u16 *)&packet->u1 = scratch->uv_v_start +  scratch->uv_u_extent; /* BYTES: Separate U and V stores change the texture setup. */
            tpage_offset = frame->tpage_abr;

            if (tpage_offset != 0) {
                base_tpage = part->tpage & (0xFFFF & ~BLEND_MASK);
                tpage_value = tpage_offset + base_tpage;
            } else {
                tpage_value = part->tpage;
            }
            packet->tpage = tpage_value;
            *(u16 *)&packet->u2 = scratch->uv_v_extent | scratch->uv_u_start; /* BYTES: Separate U and V stores change the texture setup. */
            *(u16 *)&packet->u3 = scratch->uv_v_extent | scratch->uv_u_extent; /* BYTES: Separate U and V stores change the texture setup. */
            if (packet->x0 > packet->x3) {
                right_u = packet->u3;
                packet->u3 = right_u + 0xFF;
                packet->u1 = right_u;
            }
            if (packet->y0 > packet->y3) {
                bottom_v = packet->v3; packet->v3 += 0xFF;
                packet->v2 = bottom_v;
            }
            prim_code = part->code;
            frame->color.c.code = prim_code;
            tpage_offset = scratch->sprite_flags;
            if (tpage_offset & 8) {
                origin_byte = tpage_offset & 4;
                if (origin_byte != 0) {
                    origin_byte = prim_code | 2;
                } else {
                    origin_byte = prim_code & 0xFD;
                }
                frame->color.c.code = origin_byte;
            }
            first_quad = packet;
            *(s32 *)&packet->r0 = frame->color.word; /* BYTES: Separate channels change the quad setup. */
            sprite->strip_top = packet->y0;
            strip_bottom = packet->y0 + sprite->slot_offset[0];
            packet->y3 = strip_bottom;
            packet->y2 = strip_bottom;
            addPrim(scratch->ordering_table, packet);
            packet++;
            setlen(packet, quad_words);

            *packet = *first_quad;
            row_index = 1;
            wrapped_v_offset = -0x30;
            packet->x0 += 0x40;
            packet->x1 += 0x40;
            packet->x2 += 0x40;
            packet->x3 += 0x40;
            addPrim(scratch->ordering_table, packet);
            packet++;
            do {
                setlen(packet, quad_words);
                *packet = *first_quad;
                packet->y0 = sprite->strip_top + sprite->slot_offset[row_index - 1];
                packet->y1 = sprite->strip_top + sprite->slot_offset[row_index - 1];
                packet->y2 = sprite->strip_top + sprite->slot_offset[row_index];
                packet->y3 = sprite->strip_top + sprite->slot_offset[row_index];
                row_v_offset = row_index * 0x10;
                if (row_index < 4) {
                    tail_value = packet->v0;
                    tail_uv = packet->v1;
                    tail_value += row_v_offset;
                    packet->v0 = tail_value;
                    tail_value = packet->v2;
                    tail_uv += row_v_offset;
                    packet->v1 = tail_uv;
                    tail_uv = packet->v3;
                    tail_value += row_v_offset;
                    tail_uv += row_v_offset;
                    packet->v2 = tail_value;
                    packet->v3 = tail_uv;
                } else {
                    tail_value = packet->v0;
                    tail_uv = packet->v1;
                    tail_value += wrapped_v_offset;
                    packet->v0 = tail_value;
                    tail_value = packet->v2;
                    tail_uv += wrapped_v_offset;
                    packet->v1 = tail_uv;
                    tail_uv = packet->v3;
                    tail_value += wrapped_v_offset;
                    tail_uv += wrapped_v_offset;
                    packet->v2 = tail_value;
                    packet->v3 = tail_uv;
                }
                row_quad = packet;
                addPrim(scratch->ordering_table, packet);
                packet++;
                setlen(packet, quad_words);
                *packet = *row_quad;
                wrapped_v_offset += 0x10;
                row_index += 1;
                packet->x0 += 0x40;
                packet->x1 += 0x40;
                packet->x2 += 0x40;
                packet->x3 += 0x40;
                addPrim(scratch->ordering_table, packet);
                packet++;
            } while (row_index < 8);
        } else {
            draw_callback = part->data.callback;
            if (draw_callback != NULL) {
                packet = draw_callback(sprite, callback_position, frame, part, packet);
            }
        }
        if ((s8) part->flags < 0) {
            break;
        }
        part++;
    }
    restore_mode = saved_draw_mode << 0x10;

    change = (PriorityAndQuad *)packet;
    if (restore_mode != 0) {
        SetPriority(&change->priority, 0, 1);
        addPrim(scratch->ordering_table, &change->priority);
        packet = &change->quad;
    }
    PopMatrix();
    state_page->draw_buffer->packetCursor = packet;
}

/*
 * Draws at a page-adjusted position with clipping commands and an optional black rectangle.
 * Keeping the page pointer live across setup and spelling the sign extension as one expression
 * reproduce the retail allocation and call-argument order.
 *
 * Screen position: x, then y (a page-relative row).
 *
 * Clip/fill rectangle: origin, then the size word copied verbatim.
 *
 * Link packet: tag word (next address + length), then payload.
 */
void draw_clipped_sprite_strips(TravelingSpriteEffectBody *draw_data, RECT *clip_rect, StripScreenPoint *screen_pos, u16 clear_rect, s16 draw_param)
{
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
    addPrim(&context->orderTag[528], clip_packet);

    draw_pos[0] = screen_pos->x;
    y = screen_pos->y;
    order_table = &context->orderTag[528];
    if (second_buffer) {
        y -= 0xE0;
    }
    draw_pos[1] = y;
    build_textured_sprite_strips(draw_pos, draw_data, order_table, draw_param);

    if (clear_rect != 0) {
        SpriteClipFillPacket *fill_packet = g_game_work.draw_buffer->packetCursor;

        g_game_work.draw_buffer->packetCursor = fill_packet + 1;
        fill_packet->command = 0x60000000;
        fill_packet->tag.len = 3;
        fill_packet->xy.parts.x = clip_rect->x;
        y = clip_rect->y;
        if (second_buffer) {
            y -= 0xE0;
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
s32 draw_linked_brightness_points(PointRecord *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite)
{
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
            tile->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, 0, draw_page, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != 0) {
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

/* Lets the point sink while it is above the ground, dims it and removes it when its brightness runs out. */
void fall_and_fade_strip_point(PointRecord *point, ObjectPosition *position)
{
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

/* Spawn an effect object under the parent node, placed at the parent's
 * position plus a random jitter (0..31 per axis) and the given offsets (minus half the jitter range). */
void spawn_falling_strip_point(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
                   s16 offset_y, s16 offset_z) {
    u32 color = field_28;
    ObjectNodeHeader *spawned;
    PointRecord *fields;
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
    spawned = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != 0) {
        spawned->update_callback = fall_and_fade_strip_point;
        jitter_x = rand() & 0x1F;
        position_x = parent->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = parent->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = parent->position->z.w.i;
        fields = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 0x10;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        fields->direction = field_34;
        fields->brightness = field_52;
        register_node(spawned, draw_linked_brightness_points);
        fields->color = color;
    }
}

   /* Update eight animation slots and mark completion when the countdown expires. */
void wobble_sprite_strip_offsets(TravelingSpriteEffectBody *anim_state)
{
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
void tick_strip_effect_countdown(TravelingSpriteEffectBody *strip)
{
    s16 counter;

    counter = strip->timer;
    traveling_strip_effect_updated[0] = 1;
    counter--;
    strip->timer = counter;
    if (counter <= 0) {
        NODE_MARK_REMOVE(strip);
    }
}

/* Updates a timed brightness pulse and clears the linked object flag on completion. */
void update_effect_brightness_pulse(TravelingSpriteEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    ActorRecord *object;
    SpriteFrameState *linked_sprite;
    s16 timer;
    s32 intensity;
    s32 global_flags;
    u16 linked_flags;

    object = effect->target;
    traveling_strip_effect_updated[0] = 1;
    if (object->creature.species >= MONSTER_WALL_OF_FIRE && object->creature.species <= MONSTER_ROCK) {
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
void update_inverted_mask_strip_effect(TravelingSpriteEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    RECT image_rect = {832, 256, 96, 84};
    RECT mask_rect = {832, 340, 4, 4};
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
    case 0:
        for (column = 0; column < 4; column++) {
            for (row = 0; row < 4; row++) {
                mask_rect.x = column * 0x18 + 0x340;
                mask_rect.y = row * 0x15 + 0x154;
                mask_rect.w = 0x18;
                mask_rect.h = 0x15;
                StoreImage(&mask_rect, (u32 *)strip_mask_pixels);
                while (DrawSync(1) != 0) {
                }
                pixel = strip_mask_pixels;
                for (i = 0; i < 0x18 * 0x15; i++, pixel++) {
                    if (*pixel == 0) {
                        *pixel = 0xFFFF;
                    } else {
                        *pixel = 0;
                    }
                }
                LoadImage(&mask_rect, (u32 *)strip_mask_pixels);
            }
        }
        body->state++;
        sprite->flags &= ~SPRITE_HIDDEN;
        /* fallthrough */
    case 1:
        mask_rect.x = 0x340;
        mask_rect.y = 0x100;
        width = 0x60;
        mask_rect.w = width;
        mask_rect.h = 0x54;
        center.x = 0x370;
        center.y = 0x148;
        draw_transformed_sprite_with_clip_rect(body->mask_child, &mask_rect, &center, 0, 1);
        image_rect.x = 0x340;
        image_rect.y = 0x100;
        image_rect.w = 0x60;
        image_rect.h = 0x54;
        center.x = 0x370;
        center.y = 0x12a;
        draw_clipped_sprite_strips(body->strip_child, &image_rect, &center, 1, 1);
        if (body->timer < 0x15) {
            sprite->color.c.b = (body->timer << 7) / 20;
            sprite->color.c.g = (body->timer << 7) / 20;
            sprite->color.c.r = (body->timer << 7) / 20;
        }
        if (body->timer >= 0x51) {
            sprite->color.c.b = ((0x64 - body->timer) << 7) / 20;
            sprite->color.c.g = ((0x64 - body->timer) << 7) / 20;
            sprite->color.c.r = ((0x64 - body->timer) << 7) / 20;
        }
        if (++body->timer >= 0x65) {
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

/* Updates a traveling effect, its target animation, and its cleanup state. */
void update_ledown_spell(TravelingSpellBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *owner = effect->effect.caster;
    SpritePartTexture *source_part;
    s32 part_tpage;
    SpriteFrameState *target_render;
    SVECTOR attachment;
    RECT clip = {832, 256, 96, 84};
    StripScreenPoint destination;
    s16 direction_steps_table[8][2] = {{32, 0}, {32, 32}, {0, 32}, {-32, 32}, {-32, 0}, {-32, -32}, {0, -32}, {32, -32}};
    s32 index;
    s32 result;
    s32 random_bits;
    s32 state;
    u8 kind_or_shade;
    RECT *tex_rect;

    ObjectNodeHeader *owner_object;
    ObjectPosition *owner_motion;
    u16 direction_2;
    u16 owner_z;
    ActorRecord *target_3;
    s16 (*direction_steps)[2];
    s16 *x_step;
    s16 *y_step;
    u16 end_previous_angle;
    u16 end_angle;
    state = effect->effect.phase;
    owner_object = NODE_HEADER(owner);
    owner_motion = owner_object->position;

    switch (state) {
        void *effect_object;
        ObjectPosition *target_motion_m;
    case 0:
        sprite->color.word = COLOR_NEUTRAL;
        effect->part = traveling_strip_main_command;
        sprite->source = &effect->part;
        direction_2 = FACING_DIRECTION(owner->creature.facing);
        traveling_strip_effect_updated[0] = 1;
        effect->direction = direction_2;
        effect->effect.phase++;

    /* fallthrough */
    case 1:
        if (get_sprite_attachment_vector(owner_object->sprite->source,
                                         owner_object->sprite,
                                         &attachment, 0) == 0) {
            if ((owner_object->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                return;
            }
        }

        motion->x.w.i = owner_motion->x.w.i;
        motion->y.w.i = owner_motion->y.w.i;
        owner_z = owner_motion->z.w.i;
        motion->z.w.i = owner_z;
        if ((owner_object->sprite->flags & SPRITE_OFFSCREEN) == 0) {
            motion->x.w.i += attachment.vx;
            motion->y.w.i += attachment.vy;
            motion->z.w.i += attachment.vz;
        } else {
            motion->z.w.i = owner_z - 0x40;
        }
        if ((*effect->effect.context & 0x80) == 0) {
            return;
        }
        if ((effect->flags & 4) == 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->flags |= 4;
        }
        target_3 = owner->creature.target;
        if (target_3 != 0) {
            s32 target_tile;
            SpriteFrameState *owner_info;
            s32 tile_distance;

            s32 target_height;

            target_motion_m = NODE_HEADER(target_3)->position;
            kind_or_shade = target_3->creature.species;
            target_height = entity_height_offsets[kind_or_shade] + 64;
            effect->target_height = target_motion_m->z.w.i - target_height;
            owner_info = NODE_HEADER(owner)->sprite;
            effect->next_tile_x = owner_info->tile_x +
                dir_step_x[effect->direction];
            effect->next_tile_y = owner_info->tile_y +
                dir_step_y[effect->direction];

            random_bits = owner->creature.target_tile_x;
            target_tile = owner_info->tile_x;
            if (random_bits == target_tile) {
                random_bits = owner->creature.target_tile_y;
                target_tile = owner_info->tile_y;
                tile_distance = random_bits - target_tile;
            } else {
                tile_distance = random_bits - target_tile;
            }
            if (tile_distance < 0) {
                tile_distance = -tile_distance;
            }
            effect->flight_ticks = tile_distance * 2 - 1;
        } else {
            u16 owner_height = owner->creature.ground_height;

            effect->flight_ticks = 32;
            effect->target_height = owner_height - 80;
        }
        direction_steps = direction_steps_table;

        x_step = direction_steps[effect->direction];
        motion->velocity_x.v = x_step[0] << 16;
        y_step = direction_steps[effect->direction];
        motion->velocity_y.v = y_step[1] << 16;
        motion->velocity_z.v =
            ((effect->target_height << 16) - motion->z.v) /
            effect->flight_ticks;
        effect->timer = 0;
        effect->shrinking = 0;
        effect->pulse_ticks = 0;
        effect->pulse_half_period = 5;
        effect->pulse_step = 200;
        effect->effect.phase++;
        effect->initial_ticks = effect->flight_ticks;
        effect->ticks_squared =
            effect->flight_ticks * effect->flight_ticks;
        return;

    case 2:
        index = 0;
        while (1) {
            random_bits = rand();
            spawn_falling_strip_point(NODE_HEADER(effect), effect->direction, 0x00E02020, (random_bits & 0xFF) | 0x80, 0,
                0, 0);
            index++;
            if (index >= 4) {
                break;
            }
        }
        result = is_over_floor_gap_without_target(motion->x.w.i, motion->y.w.i,
                               motion->z.w.i, owner->creature.target);
        if (result == 0) {
            u16 previous_angle;
            u16 angle;

            previous_angle = sprite->angle_z;
            angle = previous_angle + 0x190;
            sprite->angle_z = angle;
            if (angle > ANGLE_FULL_TURN) {
                sprite->angle_z = previous_angle + 0x190 - ANGLE_FULL_TURN;
            }
            if (effect->shrinking == 0) {
                sprite->scale_x += effect->pulse_step;
                sprite->scale_y += effect->pulse_step;
            } else {
                sprite->scale_x -= effect->pulse_step;
                sprite->scale_y -= effect->pulse_step;
            }
            effect->pulse_ticks++;
            if (effect->pulse_ticks >= effect->pulse_half_period) {
                effect->pulse_ticks = 0;
                effect->shrinking ^= 1;
            }
            effect->flight_ticks--;
            if (effect->flight_ticks > 0) {
                goto update_coords;
            }
            if (owner->creature.target != 0) {
                ActorRecord *current_target;

                effect->effect.phase = 3;
                effect->timer = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                current_target = owner->creature.target;
                kind_or_shade = current_target->creature.species;
                target_render = NODE_HEADER(current_target)->sprite;
                if ((u32)(kind_or_shade - MONSTER_WALL_OF_FIRE) >= 4) {
                    target_render->flags |= SPRITE_ANIM_PAUSED;
                    owner->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                }

                target_motion_m = NODE_HEADER(owner->creature.target)->position;
                motion->x.w.i = target_motion_m->x.w.i;
                motion->y.w.i = target_motion_m->y.w.i;
                motion->z.w.i = effect->target_height;
                return;
            }
        }
        effect->effect.phase = 8;
        effect->timer = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        return;

update_coords:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        return;

    case 3:
    {
        u16 previous_angle;
        u16 angle;
        s16 frame;
        StripScreenPoint *tex_dest;
        ObjectNodeHeader *upper_effect;
        ObjectNodeHeader *lower_effect;
        ObjectNodeHeader *ring_effect;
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
        if (effect->shrinking == 0) {
            sprite->scale_x += effect->pulse_step;
            sprite->scale_y += effect->pulse_step;
        } else {
            sprite->scale_x -= effect->pulse_step;
            sprite->scale_y -= effect->pulse_step;
        }
        effect->pulse_ticks++;
        if (effect->pulse_ticks >= effect->pulse_half_period) {
            effect->pulse_ticks = 0;
            effect->shrinking ^= 1;
        }

        effect->timer++;
        frame = effect->timer;
        if (frame == 1) {
            s32 rect_value;
            u16 second_y;
            u16 second_dest_y;
            u16 first_y;
            u16 first_width;
            void *rect_arg;
            void *dest_arg;
            s32 dest_x;
            s32 rect_height;
            s32 rect_x;

            tex_rect = &clip;
            rect_arg = tex_rect;
            tex_dest = &destination;
            dest_arg = tex_dest;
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
            draw_transformed_sprite_with_clip_rect(owner->creature.target, rect_arg,
                          dest_arg, 1, frame);
            rect_arg = tex_rect;
            dest_arg = tex_dest;
            clip.x = rect_x;
            second_y = 424;
            clip.y = second_y;
            rect_value = 96;
            clip.w = rect_value;
            second_dest_y = 495;
            clip.h = rect_height;
            destination.x = dest_x;
            destination.y = second_dest_y;
            draw_transformed_sprite_with_clip_rect(owner->creature.target, rect_arg,
                          dest_arg, 1, frame);
        }
        if ((s16)effect->timer != 4) {
            return;
        }

        upper_effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (upper_effect != 0) {
            u16 flags;
            u8 target_height;

            child_data = NODE_BODY(upper_effect);
            child_data->timer = 120;
            upper_effect->update_callback = tick_strip_effect_countdown;
            register_node(upper_effect, project_sprite_chain);
            child_render = upper_effect->sprite;

            child_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_render->tpage_abr = BLEND_SUBTRACT;
            child_render->depth_bias = 0;
            flags = child_render->flags;
            child_render->flags = flags | SPRITE_HIDDEN;
            child_motion = upper_effect->position;
            child_data->reserved_0A = 0;
            child_data->reserved_0C = 0;

            target_motion_m = NODE_HEADER(owner->creature.target)->position;
            child_motion->x.v = target_motion_m->x.v;
            child_motion->y.v = target_motion_m->y.v;
            child_motion->z.v = target_motion_m->z.v;
            child_render = upper_effect->sprite;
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
        lower_effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (lower_effect != 0) {
            child_data = NODE_BODY(lower_effect);
            child_data->timer = 140;
            lower_effect->update_callback = update_effect_brightness_pulse;
            register_node(lower_effect, project_sprite_chain);
            child_render = lower_effect->sprite;
            child_render->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            child_render->tpage_abr = BLEND_ADD;
            child_render->flags |= SPRITE_HIDDEN;
            child_data->owner = owner;
            child_data->target = owner->creature.target;
            child_data->parent = effect;
            child_render->depth_bias = 0;
            child_motion = lower_effect->position;
            child_data->reserved_0A = 0;
            child_data->reserved_0C = 0;

            target_motion_m = NODE_HEADER(owner->creature.target)->position;
            child_motion->x.v = target_motion_m->x.v;
            child_motion->y.v = target_motion_m->y.v;
            child_motion->z.v = target_motion_m->z.v;
            child_render = lower_effect->sprite;
            child_render->scale_x = child_render->scale_y = ONE;
            child_render->color.c.r = child_render->color.c.g = child_render->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_data->parts[0] = traveling_strip_pulse_command;
            child_render->source = child_data->parts;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, 832, 424);
            source_part = child_render->source;
            source_part->tpage = part_tpage;
        }
        ring_effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (ring_effect != 0) {
            u16 flags;
            SpritePartTexture *descriptor_src;

            child_data = NODE_BODY(ring_effect);
            child_data->timer = 120;
            ring_effect->update_callback = wobble_sprite_strip_offsets;
            register_node(ring_effect, project_sprite_chain);
            child_render = ring_effect->sprite;

            child_render->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            child_render->tpage_abr = BLEND_ADD;
            child_render->depth_bias = 0;
            flags = child_render->flags;
            child_render->flags = flags | SPRITE_HIDDEN;
            child_motion = ring_effect->position;
            child_data->reserved_0A = 0;
            child_data->reserved_0C = 0;
            index = 0;

            target_motion_m = NODE_HEADER(owner->creature.target)->position;
            child_motion->x.v = target_motion_m->x.v;
            child_motion->y.v = target_motion_m->y.v;
            child_motion->z.v = target_motion_m->z.v;
            child_render = ring_effect->sprite;
            child_render->scale_x = ONE;
            child_render->scale_y = ONE;
            child_render->color.c.r = child_render->color.c.g = child_render->color.c.b = COLOR_NEUTRAL_LEVEL;
            descriptor_src = traveling_strip_animation_slot_commands;

            do {
                child_data->parts[index] = *descriptor_src;
                descriptor_src++;
                index++;
            } while (index < 2);
            for (index = 1; index < 9; index++) {
                child_data->slot_phase[index - 1] = index << 9;
            }
            child_render->source = child_data->parts;
        }
        control_effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (control_effect != 0) {
            u16 flags;
            void *render_template;
            void *control_script;
            void *owner_target;

            child_data = NODE_BODY(control_effect);
            effect_object = control_effect;
            render_template = project_sprite_chain;
            child_data->owner = owner;
            owner_target = owner->creature.target;
            child_data->mask_child = NODE_BODY(upper_effect);
            child_data->strip_child = NODE_BODY(ring_effect);
            child_data->pulse_child = NODE_BODY(lower_effect);
            control_script = update_inverted_mask_strip_effect;
            child_data->parent = effect;
            child_data->target = owner_target;
            control_effect->update_callback = control_script;
            register_node(effect_object, render_template);
            child_render = control_effect->sprite;

            child_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_render->tpage_abr = BLEND_ADD;
            child_render->depth_bias = 0;
            flags = child_render->flags;
            child_render->flags = flags | SPRITE_HIDDEN;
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
            effect->effect.phase = 4;
            effect->timer = 0;
            effect->burst_done = 0;
            return;
        }
        return;
    }

    case 4:
        effect->timer++;
        for (index = 4; index >= 0; index--) {
        }
        index++;
        end_previous_angle = sprite->angle_z;
        end_angle = end_previous_angle + 0x190;
        sprite->angle_z = end_angle;
        if (end_angle > ANGLE_FULL_TURN) {
            sprite->angle_z = end_previous_angle + 0x190 - ANGLE_FULL_TURN;
        }
        if (effect->shrinking == 0) {
            sprite->scale_x += effect->pulse_step;
            sprite->scale_y += effect->pulse_step;
        } else {
            sprite->scale_x -= effect->pulse_step;
            sprite->scale_y -= effect->pulse_step;
        }
        effect->pulse_ticks++;
        if (effect->pulse_ticks >= effect->pulse_half_period) {
            effect->pulse_ticks = 0;
            effect->shrinking ^= 1;
        }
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

    case 5:
        if (effect->burst_done == 0) {
            return;
        }
        result = 0xFF;
        if (current_spell_effect_variant != result) {
            result = effect->effect.variant;
        }
        try_halve_actor_defense(owner->creature.target, result, owner);

        effect->timer = 0;
        effect->effect.phase++;
        return;

    case 6:
        effect->timer++;
        if ((s16)effect->timer < 11) {
            return;
        }
        target_render = NODE_HEADER(owner->creature.target)->sprite;
        target_render->flags &= ~SPRITE_ANIM_PAUSED;
        owner->creature.target->creature.property_flags &= ~ACTOR_MOTION_HELD;
        owner->creature.target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        target_render->color.c.r = target_render->color.c.g = target_render->color.c.b = COLOR_NEUTRAL_LEVEL;
        effect->effect.phase = 8;
        effect->timer = 30;
        return;

    case 8:
    {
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
            g_dungeon_status.active_actor = 0;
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
