#include "dungeon/effect/mesh/wave_sprite_sources.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/sprite.h"
#include "shared/object_node_flags.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/audio_commands.h"
#include "sdk/libgpu.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus/data.h"
#include "dungeon/system/random.h"
#include "dungeon/actor.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/mesh/timed_wave_particle.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "shared/dungeon_effect_views.h"
#include "shared/entity.h"
#include "modules/dungeon_native_abi.h"
#include "shared/object_flags.h"
#include "shared/entity_height_offsets.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/effect.h"
#include "shared/actor_property_flags.h"
#include "dungeon/effect/mesh_callbacks_api.h"
/* Wave-displaced sprite strips, shaded particles, timed fades, and projectile impact effects. */

void (*const dungeon_1918800_entry)(struct ProjectileSelf *self, struct ObjectPosition *position, struct SpriteFrameState *render_data) = update_losleep_spell;
const PackedGpuRect wave_texture_rect = {.rect = {832, 340, 96, 84}};
const PackedGpuRect wave_source_rect = {.rect = {832, 256, 96, 84}};
const UnalignedDirectionSteps wave_direction_steps = {{{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,65504},{0,65504},{32,65504}}};


/* Draw sprite parts as textured strips displaced by a wave along either axis. */
void draw_wave_distorted_sprite(WaveScreenOrigin *screen_pos, ParticleState *wave, void *context, u32 *ordering_table, s32 draw_control)
{
    POLY_FT4 base_quad;
    POLY_FT4 strip_quad;
    s16 saved_draw_control;
    ObjectPosition *callback_arg;
    SpritePartCommand *part;
    s32 phase;
    s32 row_phase;
    s32 column_phase;
    SpritePartCallback draw_part;
    PriorityAndQuad *change;
    POLY_FT4 *packet;
    SpriteFrameState *sprite;
    GameWork *globals;
    s32 wave_index;
    SpriteQuadScratch *scratch;
    globals = &g_game_work;
    sprite = NODE_HEADER(context)->sprite;
    part = sprite->source;
    callback_arg = NODE_HEADER(context)->position;
    scratch = SPRITE_SCRATCH;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz = scratch->vertices[3].vz = 0;
    packet = g_game_work.draw_buffer->packetCursor;
    change = g_game_work.draw_buffer->packetCursor;
    scratch->ordering_table = ordering_table;
    scratch->sort_depth = 0;
    scratch->screen_origin.point.x = screen_pos->x - 0xA0;
    scratch->screen_origin.point.y = screen_pos->y - 0x78;
    saved_draw_control = draw_control;
    if (saved_draw_control != 0) {
        SetPriority(&change->priority, 0, 0);
        addPrim(scratch->ordering_table, &change->priority);
        packet = &change->quad;
    }
    effect_view_matrix.t[2] = globals->view.projection_distance;
    PushMatrix();
    scratch->input.vx = globals->view.camera_rotation.parts.camera_rotation_x;
    scratch->input.vy = globals->view.camera_rotation.parts.camera_rotation_y;
    scratch->input.vz = globals->view.camera_rotation.parts.viewAngle;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z - scratch->input.vy;
    scratch->angles.vy = (((scratch->input.vz + 0x100) & 0x1FF) - 0x100) + sprite->angle_y;
    scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
    scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = 0x1000;
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(&effect_view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    scratch->sprite_flags = sprite->flags;
    for (;;) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            scratch->uv_u_start = part->data.texture.u0;
            scratch->uv_v_start = part->data.texture.v0;
            scratch->uv_u_extent = part->data.texture.width;
            scratch->uv_v_extent = part->data.texture.height;
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                scratch->vertices[0].vx = scratch->vertices[2].vx = -part->offset_x - scratch->extent_x;
                scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx - scratch->uv_u_extent;
            }
            else {
                scratch->vertices[0].vx = scratch->vertices[2].vx = part->offset_x - scratch->extent_x;
                scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx + scratch->uv_u_extent;
            }
            if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                scratch->vertices[0].vy = scratch->vertices[1].vy = -part->offset_y - scratch->extent_y;
                scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy - scratch->uv_v_extent;
            }
            else {
                scratch->vertices[0].vy = scratch->vertices[1].vy = part->offset_y - scratch->extent_y;
                scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy + scratch->uv_v_extent;
            }
            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                &scratch->depth_cue, &scratch->gte_flag);
            packet->x0 = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
            packet->y0 = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
            packet->x1 = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
            packet->y1 = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
            packet->x2 = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
            packet->y2 = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
            packet->x3 = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
            packet->y3 = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
            setlen(packet, GPU_POLY_FT4_LENGTH);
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
            if (sprite->clut != 0) {
                if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                    packet->clut = sprite->clut;
                }
                else {
                    packet->clut = sprite->clut + part->clut;
                }
            }
            else {
                packet->clut = part->clut;
            }
            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(s16 *) &packet->u0 = scratch->uv_v_start + scratch->uv_u_start;
            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(s16 *) &packet->u1 = scratch->uv_v_start + scratch->uv_u_extent;
            if (sprite->tpage_abr != 0) {
                packet->tpage = sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
            }
            else {
                packet->tpage = part->tpage;
            }
            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(s16 *) &packet->u2 = scratch->uv_v_extent | scratch->uv_u_start;
            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
            *(s16 *) &packet->u3 = scratch->uv_v_extent | scratch->uv_u_extent;
            if (packet->x0 > packet->x3) {
                packet->u1 = packet->u3--;
            }
            if (packet->y0 > packet->y3) {
                packet->v2 = packet->v3--;
            }
            sprite->color.c.code = part->code;
            if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                if (scratch->sprite_flags & SPRITE_SEMI_TRANS) {
                    sprite->color.c.code |= GPU_CODE_SEMI_TRANS;
                } else {
                    sprite->color.c.code &= ~GPU_CODE_SEMI_TRANS;
                }
            }
            /* BYTES: The sprite color and command are written together. Separate members generate four byte stores. */
            *(s32 *) &packet->r0 = sprite->color.word;
            base_quad = *packet;
            strip_quad = base_quad;
            phase = wave->rotation_angle;
            wave_index = 0;
            if (wave->wave_axis == 0) {
                do {
                    setlen(packet, GPU_POLY_FT4_LENGTH);
                    *packet = base_quad;
                    packet->x0 += ((rsin(phase) * wave->levels[wave_index]) >> 0x10);
                    packet->x1 += ((rsin(phase) * wave->levels[wave_index]) >> 0x10);
                    row_phase = phase + wave->phase_step;
                    if (row_phase > ANGLE_FULL_TURN) {
                        row_phase -= ANGLE_FULL_TURN;
                    }
                    packet->x2 += ((rsin(row_phase) * wave->levels[wave_index]) >> 0x10);
                    packet->x3 += ((rsin(row_phase) * wave->levels[wave_index]) >> 0x10);
                    if (++wave_index >= 0x60) {
                        wave_index = 0;
                    }
                    packet->y0 = strip_quad.y0;
                    packet->y1 = strip_quad.y0;
                    packet->y2 = strip_quad.y0 + 1;
                    packet->y3 = strip_quad.y0 + 1;
                    packet->v0 = strip_quad.v0;
                    packet->v1 = strip_quad.v0;
                    packet->v2 = strip_quad.v0 + 1;
                    packet->v3 = strip_quad.v0 + 1;
                    addPrim(scratch->ordering_table, packet);
                    strip_quad = *packet;
                    strip_quad.y0++;
                    strip_quad.v0++;
                    phase = row_phase + wave->phase_step;
                    packet++;
                    if (phase > ANGLE_FULL_TURN) {
                        phase -= ANGLE_FULL_TURN;
                    }
                } while (strip_quad.y0 < base_quad.y2);
            }
            else {
                do {
                    setlen(packet, GPU_POLY_FT4_LENGTH);
                    *packet = base_quad;
                    packet->y0 += ((rsin(phase) * wave->levels[wave_index]) >> 0x10);
                    packet->y2 += ((rsin(phase) * wave->levels[wave_index]) >> 0x10);
                    column_phase = phase + wave->phase_step;
                    if (column_phase > ANGLE_FULL_TURN) {
                        column_phase -= ANGLE_FULL_TURN;
                        packet->y1 += ((rsin(column_phase) * wave->levels[wave_index]) >> 0x10);
                        packet->y3 += ((rsin(column_phase) * wave->levels[wave_index]) >> 0x10);
                        wave_index++;
                    } else {
                        packet->y1 += ((rsin(column_phase) * wave->levels[wave_index]) >> 0x10);
                        packet->y3 += ((rsin(column_phase) * wave->levels[wave_index]) >> 0x10);
                        wave_index++;
                    }
                    if (wave_index >= 0x60) {
                        wave_index = 0;
                    }
                    packet->x0 = strip_quad.x0;
                    packet->x2 = strip_quad.x0;
                    packet->x1 = strip_quad.x0 + 1;
                    packet->x3 = strip_quad.x0 + 1;
                    packet->u0 = strip_quad.u0;
                    packet->u2 = strip_quad.u0;
                    packet->u1 = strip_quad.u0 + 1;
                    packet->u3 = strip_quad.u0 + 1;
                    addPrim(scratch->ordering_table, packet);
                    strip_quad = *packet;
                    strip_quad.x0++;
                    strip_quad.u0++;
                    phase = column_phase + wave->phase_step;
                    packet++;
                    if (phase >= 0x1001) {
                        phase -= 0x1000;
                    }
                } while (strip_quad.x0 < base_quad.x1);
            }
        }
        else {
            draw_part = part->data.callback;
            if (draw_part != 0) {
                packet = draw_part(context, callback_arg, sprite, part, packet);
            }
        }
        if ((s8) part->flags < 0) {
            break;
        }
        part++;
    }
    change = (PriorityAndQuad *)packet;
    if (saved_draw_control != 0) {
        SetPriority(&change->priority, 0, 1);
        addPrim(scratch->ordering_table, &change->priority);
        packet = &change->quad;
    }
    PopMatrix();
    globals->draw_buffer->packetCursor = packet;
}



/* Queue drawing with an optional cleared rectangle, then restore the drawing area. */
void draw_wave_sprite_in_draw_area(ParticleState *wave, void *context, GpuRectBuffer *restore_area, SignedPair16 *draw_pos,
                   u32 clear_area, s32 draw_option)
{
    s32 signed_option;
    GpuContext *tail_state;
    WaveScreenOrigin pos;
    u16 clear_enabled;
    GpuContext *state;
    GpuContext **state_ptr;
    DR_AREA *packet;
    u32 *ordering_table;
    s16 offset_y;
    s32 y;
    s32 saved_option = draw_option;

    state = g_game_work.draw_buffer;
    state_ptr = &g_game_work.draw_buffer;
    packet = state->packetCursor;
    offset_y = state != upper_draw_context;
    state->packetCursor = packet + 1;
    clear_enabled = clear_area;

    SetDrawArea(packet, &g_game_work.draw_buffer->draw.clip);
    addPrim(&state->orderTag[528], packet);

    pos.x = draw_pos->x;
    y = draw_pos->y;
    ordering_table = &state->orderTag[528];
    if (offset_y) {
        y -= 0xE0;
    }
    pos.y = y;

    signed_option = (s16)saved_option;
    draw_wave_distorted_sprite(&pos, wave, context, ordering_table, signed_option);

    if (clear_enabled != 0) {
        SpriteClipFillPacket *clear_packet;
        GpuContext *alloc_state;

        alloc_state = g_game_work.draw_buffer;
        clear_packet = alloc_state->packetCursor;
        alloc_state->packetCursor = clear_packet + 1;
        clear_packet->command = GPU_COLOR_WORD(GPU_TILE, 0);
        clear_packet->tag.len = GPU_TILE_LENGTH;
        clear_packet->xy.parts.x = restore_area->rect.x;
        y = restore_area->rect.y;
        if (offset_y) {
            y -= 0xE0;
        }
        clear_packet->xy.parts.y = y;
        clear_packet->size = restore_area->words[1];
        addPrim(&state->orderTag[528], clear_packet);
    }

    tail_state = state_ptr[0];
    packet = tail_state->packetCursor;
    tail_state->packetCursor = packet + 1;
    SetDrawArea(packet, &restore_area->rect);
    addPrim(ordering_table, packet);
}


/* Projects each linked point and queues a brightness-scaled shaded point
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


/* Return a random sign of either -1 or 1. */
s32 choose_random_sign(void) {
    s32 sign;

    sign = rand() & 1;
    if (sign == 0) {
        sign = -1;
    }
    return sign;
}


/* Let the point sink while it is above the ground, dim it and remove it when its brightness runs out. */
void lower_and_fade_effect_point(PointRecord *point, ObjectPosition *position)
{
    wave_effect_update_flag = 1;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                      position->z.w.i + 2)) {
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}


/* Spawn an effect object under the parent node, placed at the parent's
 * position plus a random jitter (0..31 per axis) and the given offsets (minus half the jitter range). */
void create_random_jitter_child(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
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
        spawned->update_callback = lower_and_fade_effect_point;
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


/* Decrement the record counter and set completion flags when it reaches zero. */
void tick_wave_effect_countdown(CountdownRecord *countdown)
{
    wave_effect_update_flag = 1;
    countdown->ticks_left--;
    if (countdown->ticks_left <= 0) {
        NODE_MARK_REMOVE(countdown);
    }
}


/* Update the effect's fade and rotation, draw it, and flag completion at its final frame. */
void update_expanding_wave_impact_effect(ParticleState *effect, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GpuRectBuffer source;
    SignedPair16 derived;
    s32 frame;
    s32 peak_frame;
    s32 end_frame;
    s32 state;
    s32 next_state;
    s32 fade_in;
    s32 fade_out;
    s32 shade_index;
    u16 angle;
    s16 next_angle;
    s32 vertex_x;
    s32 vertex_y;

    source = wave_texture_rect;
    frame = effect->frame;
    peak_frame = effect->peak_frame;
    wave_effect_update_flag = 1;

    if (frame < peak_frame) {
        fade_in = (frame << 7) / peak_frame;
        sprite->scale_x += 0x50;
        sprite->scale_y += 0x50;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_in;
    } else {
        end_frame = effect->unk_02;
        fade_out = ((end_frame - frame) << 7) / (end_frame - peak_frame);
        vertex_x = sprite->scale_x;
        vertex_y = sprite->scale_y;
        vertex_x += 0x50;
        vertex_y += 0x50;
        sprite->scale_x = vertex_x;
        sprite->scale_y = vertex_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_out;
    }

    angle = effect->rotation_angle;
    next_angle = angle - 0x28;
    effect->rotation_angle = next_angle;
    if (next_angle < 0) {
        effect->rotation_angle = angle + 0xFD8;
    }

    if (effect->frame < 0x32) {
        for (shade_index = 0; shade_index < 96; shade_index++) {
            effect->levels[shade_index] = 0x46;
        }
        state = effect->phase;
        effect->phase_step = 0x64;
    } else {
        state = effect->phase;
        effect->phase_step = 0x64;
    }
    next_state = (u16)effect->phase + 1;
    switch (state) {
    case 0:
        effect->phase = next_state;
        sprite->flags &= ~SPRITE_HIDDEN;
        break;
    case 1:
        break;
    default:
        return;
    }

    derived.x = source.rect.x + (source.rect.w >> 1);
    derived.y = source.rect.y + 0x3C;
    draw_wave_sprite_in_draw_area(effect, effect->flash_state, &source, &derived, 1, 1);

    effect->frame++;
    if (effect->frame == effect->unk_02) {
        NODE_MARK_REMOVE(effect);
    }
}


/* Updates a grayscale fade, advances its progress, and flags completion. */
void advance_grayscale_fade(ParticleState *particle, s32 unused, SpriteFrameState *sprite)
{
    s32 current;
    s32 target;
    s32 limit;
    s16 intensity;

    current = particle->frame;
    target = particle->peak_frame;
    wave_effect_update_flag = 1;

    if (current < target) {
        intensity = (current * 0x60) / target;
        sprite->color.c.b = intensity;
    } else {
        limit = particle->unk_02;
        intensity = ((limit - current) * 0x60) / (limit - target);
        sprite->color.c.b = intensity;
    }
    sprite->color.c.r = sprite->color.c.g = intensity;

    particle->frame++;
    if (particle->frame >= particle->unk_02) {
        NODE_MARK_REMOVE(particle);
    }
}

/* Update a timed visual effect using its owner's appearance and position. */
void animate_target_wave_distortion(ParticleState *wave, ObjectPosition *position_out, SpriteFrameState *sprite) {
    GpuRectBuffer origin;
    SignedPair16 anchor;
    s32 level_index;
    u8 intensity;
    s16 frame_or_phase;
    u16 effect_flags;
    void *owner;
    SpriteFrameState *motion;
    ObjectPosition *owner_position;
    u16 saved_scale_x;
    u16 saved_scale_y;
    s32 one;

    origin = wave_source_rect;
    wave_effect_update_flag = 1;
    wave->rotation_angle += 0xC8;

    if (wave->unk_02 < 0x32) {
        for (level_index = 0; level_index < 0x60; level_index++) {
            wave->levels[level_index]++;
        }
    } else {
        for (level_index = 0; level_index < 0x60; level_index++) {
            intensity = wave->levels[level_index];
            if (intensity != 0) {
                wave->levels[level_index] = intensity - 1;
            }
        }
    }

    frame_or_phase = wave->unk_02;
    if (frame_or_phase < 0x15) {
        intensity = (frame_or_phase * 6) - 0x79;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    } else if (frame_or_phase >= 0x50) {
        intensity = ((0x64 - frame_or_phase) * 6) - 0x80;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    }

    wave->phase_step += 4;
    owner = wave->target;
    owner_position = NODE_HEADER(owner)->position;
    motion = NODE_HEADER(owner)->sprite;
    position_out->x.v = owner_position->x.v;
    position_out->y.v = owner_position->y.v;
    position_out->z.v = owner_position->z.v;

    switch (wave->phase) {
    case 0:
        wave->phase++;
        effect_flags = sprite->flags & ~SPRITE_HIDDEN;
        sprite->flags = effect_flags;
        sprite->flags = effect_flags | (motion->flags & (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        sprite->tpage_abr = motion->tpage_abr;
        sprite->color.c.r = motion->color.c.r;
        sprite->color.c.g = motion->color.c.g;
        sprite->color.c.b = motion->color.c.b;
        motion->flags |= SPRITE_HIDDEN;
        break;
    case 1:
        break;
    default:
        return;
    }
    one = 1;
    anchor.x = origin.rect.x + (origin.rect.w >> 1);
    anchor.y = origin.rect.y + 0x48;
    saved_scale_x = motion->scale_x;
    saved_scale_y = motion->scale_y;
    sprite->scale_x = saved_scale_x;
    sprite->scale_y = motion->scale_y;
    motion->scale_x = motion->scale_y = ONE;
    draw_wave_sprite_in_draw_area(wave, wave->target, &origin, &anchor, one, one);
    motion->scale_x = saved_scale_x;
    motion->scale_y = saved_scale_y;

    wave->unk_02++;
    if (wave->unk_02 >= 0x65) {
        wave->unk_02 = 0;
        wave->phase++;
        motion->flags &= ~SPRITE_HIDDEN;
        wave->source->timed_wave_done = one;
        NODE_MARK_REMOVE(wave);
    }
}



typedef struct OutPair {
    SVECTOR attachment;
    GpuRectBuffer pair;
} OutPair;



/* SpellEffectHeader.phase of update_losleep_spell. */
enum WaveProjectilePhase {
    WAVE_PROJECTILE_BEGIN = 0,
    WAVE_PROJECTILE_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    WAVE_PROJECTILE_FLY = 2, /* to the target; without one, or when the way is blocked, go to WAIT_PARTS */
    WAVE_PROJECTILE_ARRIVE = 3, /* four ticks */
    WAVE_PROJECTILE_SPARKS = 4, /* sparks around the target for 80 ticks, then try to put it to sleep; ends 40 ticks later */
    WAVE_PROJECTILE_WAIT_IMPACT = 5, /* wait for the end of the impact effect */
    WAVE_PROJECTILE_DELAY = 6, /* eleven ticks */
    WAVE_PROJECTILE_UNUSED = 7, /* nothing sets it */
    WAVE_PROJECTILE_WAIT_PARTS = 8, /* wait until no part is left, then remove */
};

/* Update a projectile effect, spawn impact particles, and advance its cleanup state. */
void update_losleep_spell(ProjectileSelf *self, ObjectPosition *position, SpriteFrameState *sprite)
{
    ActorRecord *parent;
    ObjectNodeHeader *parent_base;
    ObjectPosition *target_pos;
    ObjectPosition *origin;
    OutPair out_pair;
    UnalignedDirectionSteps velocities;
    s32 state;

    ObjectNodeHeader *impact;
    parent = self->effect.caster;
    velocities = wave_direction_steps;
    parent_base = NODE_HEADER(parent);
    state = self->effect.phase;
    origin = parent_base->position;
    switch (state) {
        s32 index;
        u32 reg_tmp;
        ObjectPosition *flash_pos;
        s32 flags;
        ParticleState *particle_state;
        s32 angle;

    case WAVE_PROJECTILE_BEGIN:
    {
        s32 packed_pos;
        s32 packed_size;
        DungeonParameters *colors;
        s32 phase;
        sprite->color.word = COLOR_NEUTRAL;
        packed_pos = 0x1400340;
        self->sprite_part = wave_projectile_sprite_source;
        packed_size = 0x400040;
        colors = &wave_projectile_ellipse_parameters;
        sprite->source = &self->sprite_part;
        self->direction = FACING_DIRECTION(parent->creature.facing);
        colors->center_color.c.r = COLOR_NEUTRAL_LEVEL;
        colors->center_color.c.g = COLOR_NEUTRAL_LEVEL;
        colors->center_color.c.b = COLOR_NEUTRAL_LEVEL;
        colors->outer_color.c.r = 4;
        colors->outer_color.c.g = 4;
        colors->outer_color.c.b = 4;
        out_pair.pair.words[0] = packed_pos;
        out_pair.pair.words[1] = packed_size;
        draw_textured_ellipse(colors, &out_pair.pair, 1, 0);
        wave_effect_update_flag = 1;
        phase = self->effect.phase++;
    }

    /* fallthrough */
    case WAVE_PROJECTILE_AT_CASTER:
    {
        ActorRecord *target;
        SpriteFrameState *parent_data;
        u32 step_result;
        s32 origin_z;
        s8 frames;
        s16 frames_copy;
        s32 tile_distance;
        s32 tile;

        if (get_sprite_attachment_vector(parent_base->sprite->source,
                parent_base->sprite, &out_pair.attachment, 0) == NULL && !(parent_base->sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        origin_z = (u16)origin->z.w.i;
        position->z.w.i = origin_z;
        if (!(parent_base->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += out_pair.attachment.vx;
            position->y.w.i += out_pair.attachment.vy;
            position->z.w.i += out_pair.attachment.vz;
        } else {
            position->z.w.i = origin_z - 0x40;
        }
        if (!(*self->effect.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        if (!(self->flags & 4)) {
            register_node(NODE_HEADER(self), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.b = 0x20;
            sprite->color.c.r = 0x20;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->color.c.g = 0xE0;
            sprite->scale_x = sprite->scale_y = 2000;
            sprite->flags &= (~(SPRITE_FLIP_X | SPRITE_FLIP_Y));
            self->flags |= 4;
            target = parent->creature.target;
        } else {
            target = parent->creature.target;
        }
        if (target != 0) {
            target_pos = NODE_HEADER(target)->position;
            self->target_z = target_pos->z.w.i - (entity_height_offsets[target->creature.species] >> 1);
            parent_data = NODE_HEADER(parent)->sprite;
            self->tile_x = parent_data->tile_x
            + dir_step_x[self->direction];
            self->tile_y = parent_data->tile_y
            + dir_step_y[self->direction];
            flags = parent->creature.target_tile_x;
            tile = parent_data->tile_x;
            if (flags != tile) {
                flags -= tile;
            } else {
                flags = parent->creature.target_tile_y;
                tile = parent_data->tile_y;
                flags -= tile;
            }
            tile_distance = abs(flags);
            self->frames_left = tile_distance * 2 - 1;
        } else {
            self->target_z = parent->creature.ground_height - 0x50;
            self->frames_left = 0x20;
        }
        position->velocity_x.v = velocities.entries[self->direction].x << 16;
        position->velocity_y.v = velocities.entries[self->direction].y << 16;
        position->velocity_z.v = ((self->target_z << 16)
            - position->z.v)
        / self->frames_left;
        self->timer = 0;
        self->shrinking = 0;
        self->pulse_ticks = 0;
        self->pulse_period = 5;
        self->pulse_step = 200;
        self->effect.phase++;
        self->frames_copy = self->frames_left;
        step_result = self->frames_left << 24;
        frames = step_result >> 24;
        frames_copy = frames;
        reg_tmp = frames * frames_copy;
        self->frames_squared = reg_tmp;
        return;
    }

    case WAVE_PROJECTILE_FLY:
    {
        s32 random_bits;
        s32 hit_result;
        ObjectNodeHeader *flash;
        SpriteFrameState *flash_data;
        ParticleState *flash_state;
        void *animation;
        SpriteFrameState *impact_data;

        for (index = 0; index < 8; index++) {
            ObjectNodeHeader *emitter;
            s32 color;
            s32 intensity;
            random_bits = rand();
            emitter = NODE_HEADER(self);
            color = 0x40E020;
            intensity = (random_bits & 0xFF) | 0x80;
            create_random_jitter_child(emitter, self->direction, color, intensity, 0, 0, 0);
        }
        hit_result = is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
            position->z.w.i, parent->creature.target);
        if (hit_result << 16) {
            self->effect.phase = WAVE_PROJECTILE_WAIT_PARTS;
            self->timer = 0;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            return;
        }
        angle = sprite->angle_z;
        angle += ANGLE_QUARTER_TURN;
        if (angle > ANGLE_FULL_TURN) {
            angle -= ANGLE_FULL_TURN;
        }
        sprite->angle_z = angle;
        if (self->shrinking == 0) {
            sprite->scale_x += self->pulse_step;
            sprite->scale_y += self->pulse_step;
        } else {
            sprite->scale_x -= self->pulse_step;
            sprite->scale_y -= self->pulse_step;
        }
        self->pulse_ticks++;
        if (self->pulse_ticks >= self->pulse_period) {
            self->pulse_ticks = 0;
            self->shrinking ^= 1;
        }
        self->frames_left--;
        if (self->frames_left <= 0) {
            if (parent->creature.target != 0) {
                self->effect.phase = WAVE_PROJECTILE_ARRIVE;
                self->timer = 0;
                target_pos = NODE_HEADER(parent->creature.target)->position;
                position->x.w.i = target_pos->x.w.i;
                position->y.w.i = target_pos->y.w.i;
                position->z.w.i = target_pos->z.w.i
                - entity_height_offsets[parent->creature.target->creature.species];
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                flash = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (flash != 0) {
                    CountdownRecord *countdown = NODE_BODY(flash);
                    countdown->ticks_left = 120;
                    flash->update_callback = tick_wave_effect_countdown;
                    register_node(flash, project_sprite_chain);
                    flash_data = flash->sprite;
                    flash_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    flash_data->tpage_abr = 0;
                    flash_data->depth_bias = 0;
                    flash_data->flags |= SPRITE_HIDDEN;
                    target_pos = NODE_HEADER(parent->creature.target)->position;
                    flash_pos = flash->position;
                    flash_pos->x.v = target_pos->x.v;
                    flash_pos->y.v = target_pos->y.v;
                    flash_pos->z.v = target_pos->z.v;
                    flash_data = flash->sprite;
                    flash_data->scale_x = flash_data->scale_y = ONE;
                    flash_data->color.c.r = flash_data->color.c.g = flash_data->color.c.b = COLOR_NEUTRAL_LEVEL;
                    flash_state = NODE_BODY(flash);
                    flash_state->anim = wave_target_flash_sprite_source;
                    flash_data->source = &flash_state->anim;
                }
                impact = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (impact != 0) {
                    particle_state = NODE_BODY(impact);
                    particle_state->unk_02 = 0x50;
                    particle_state->peak_frame = 0x14;
                    particle_state->frame = 0;
                    particle_state->parent = parent;
                    particle_state->target = parent->creature.target;
                    particle_state->source = self;
                    flash_state = NODE_BODY(flash);
                    particle_state->flash_state = flash_state;
                    for (index = 0; index < 96; index++) {
                        particle_state->levels[index] = 0;
                    }
                    particle_state->phase_step = 0;
                    impact->update_callback = update_expanding_wave_impact_effect;
                    register_node(impact, project_sprite_chain);
                    impact_data = impact->sprite;
                    impact_data->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    impact_data->tpage_abr = BLEND_ADD_QUARTER;
                    impact_data->depth_bias = 6;
                    impact_data->flags |= SPRITE_HIDDEN;
                    flash_pos = impact->position;
                    flash_pos->x.v = position->x.v;
                    flash_pos->y.v = position->y.v;
                    flash_pos->z.v = position->z.v + 0x400000;
                    impact_data = impact->sprite;
                    impact_data->scale_x = ONE * 2;
                    impact_data->scale_y = ONE * 3 / 2;
                    impact_data->color.c.r = impact_data->color.c.g = impact_data->color.c.b = 0;
                    particle_state->anim = wave_projectile_impact_sprite_source;
                    animation = &particle_state->anim;
                    impact_data->source = animation;
                }
            } else {
                self->effect.phase = WAVE_PROJECTILE_WAIT_PARTS;
                self->timer = 0;
            }
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            sprite->scale_y = 0;
            sprite->scale_x = 0;
            return;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        return;
    }

    case WAVE_PROJECTILE_ARRIVE:
    {
        s16 ticks;
        SpriteFrameState *flash_data;
        s32 render_flags;

        ticks = ++self->timer;
        if (ticks != 4) {
            return;
        }
        impact = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (impact != 0) {
            particle_state = NODE_BODY(impact);
            particle_state->parent = parent;
            particle_state->target = parent->creature.target;
            particle_state->source = self;
            for (index = 0; index < 96; index++) {
                particle_state->levels[index] = 0;
            }
            particle_state->phase_step = 0;
            impact->update_callback = animate_target_wave_distortion;
            register_node(impact, project_sprite_chain);
            flash_data = impact->sprite;
            render_flags = flash_data->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            flash_data->flags = render_flags;
            flash_data->tpage_abr = BLEND_ADD;
            flash_data->flags = render_flags | SPRITE_HIDDEN;
            target_pos = NODE_HEADER(parent->creature.target)->position;
            flash_pos = impact->position;
            flash_pos->x.v = target_pos->x.v;
            flash_pos->y.v = target_pos->y.v;
            flash_pos->z.v = target_pos->z.v;
            flash_data = impact->sprite;
            flash_data->scale_x = flash_data->scale_y = ONE;
            flash_data->color.c.r = flash_data->color.c.g = flash_data->color.c.b = COLOR_NEUTRAL_LEVEL;
            particle_state->anim = wave_target_hit_sprite_source;
            flash_data->source = &particle_state->anim;
        }
        if (self->timer != 4) {
            return;
        }
        self->effect.phase = WAVE_PROJECTILE_SPARKS;
        self->timer = 0;
        self->timed_wave_done = 0;
        return;
    }

    case WAVE_PROJECTILE_SPARKS:
    {
        s16 ticks;
        SpriteFrameState *particle_data;
        SpriteFrameState *target_data;
        s32 random_bonus;
        s32 amount;
        s32 offset_radius;
        s32 height_random;
        s32 offset_sign;
        s16 effect_kind;
        s32 power_bonus;

        ticks = ++self->timer;
        if (!((ticks & 3) != 0 || ticks >= 80)) {
            impact = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (impact != 0) {
                particle_state = NODE_BODY(impact);
                particle_state->unk_02 = 20;
                particle_state->peak_frame = 10;
                particle_state->frame = 0;
                impact->update_callback = advance_grayscale_fade;
                register_node(impact, project_sprite_chain);
                particle_data = impact->sprite;
                particle_data->tpage_abr = BLEND_ADD;
                particle_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                target_pos = NODE_HEADER(parent->creature.target)->position;
                flash_pos = impact->position;
                offset_radius = rand();
                offset_sign = choose_random_sign();
                offset_radius &= 0x1F;
                offset_radius += 16;
                reg_tmp = offset_radius * offset_sign;
                angle = reg_tmp << 16;
                flash_pos->x.v = target_pos->x.v + angle;
                offset_radius = rand();
                offset_sign = choose_random_sign();
                offset_radius &= 0x1F;
                offset_radius += 16;
                reg_tmp = offset_radius * offset_sign;
                angle = reg_tmp << 16;
                flash_pos->y.v = target_pos->y.v + angle;
                height_random = rand();
                flash_pos->z.v = target_pos->z.v
                - (entity_height_offsets[parent->creature.target->creature.species] << 15)
                - ((height_random & 0x1F) << 16);
                particle_data = impact->sprite;
                target_data = NODE_HEADER(parent->creature.target)->sprite;
                particle_data->scale_x = target_data->scale_x >> 1;
                particle_data->scale_y = target_data->scale_y >> 1;
                particle_data->color.c.r = particle_data->color.c.g = particle_data->color.c.b = 0;
                particle_state->anim = wave_target_hit_sprite_source;
                particle_data->source = &particle_state->anim;
            }
        }
        if (self->timer == 80) {
            if (try_reflect_spell_with_mirror(parent->creature.target, ACTOR_ELEMENT_WIND, parent) == 0) {
                random_bonus = generate_random_value();
                power_bonus = self->effect.variant >> 2;
                random_bonus = (random_bonus & 3) + 4;
                amount = power_bonus + random_bonus;
                if (current_spell_effect_variant == 0xFF) {
                    effect_kind = 0xFF;
                } else {
                    effect_kind = 16;
                }
                try_apply_sleep_effect(parent->creature.target, effect_kind, amount);
            }
        }
        if (self->timer < 120) {
            return;
        }
        self->effect.phase++;
        self->timer = 0;
        return;
    }

    case WAVE_PROJECTILE_WAIT_IMPACT:
        if (self->timed_wave_done == 0) {
            return;
        }

        self->effect.phase++;
        self->timer = 0;
        return;

    case WAVE_PROJECTILE_DELAY:
    {
        s16 ticks;
        ticks = ++self->timer;
        if (ticks < 11) {
            return;
        }
        self->effect.phase = WAVE_PROJECTILE_WAIT_PARTS;
        self->timer = 30;
        return;
    }

    case WAVE_PROJECTILE_WAIT_PARTS:
    {
        s16 ticks;
        s32 effect_active;
        ticks = self->timer++;
        if ((s16)(ticks + 1) < 31) {
            return;
        }
        effect_active = wave_effect_update_flag;
        self->timer = ticks;
        if (effect_active == 0) {
            g_dungeon_status.active_actor = 0;
            (NODE_HEADER(self)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        wave_effect_update_flag = 0;
        return;
    }

    case WAVE_PROJECTILE_UNUSED:
    default:
        return;
    }

}
