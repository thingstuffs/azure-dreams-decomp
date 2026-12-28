#include "engine/graphics/sprite_list.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "slus/imports.h"
#include "slus.h"
#include "sdk/libc.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
#include "engine/graphics.h"
/* Shaded particle rendering, scattered sprite motion, and projectile burst and impact effects. */
#include "dungeon/effect/particle/render_textured_effect_parts.h"
#include "dungeon/effect/particle.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "modules/dungeon_native_abi.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"
#include "shared/actor_status_flags.h"
#include "dungeon/data.h"

void (*const dungeon_183a800_entry)(ProjectileBurstImpactBody *, ObjectPosition *, SpriteFrameState *) = update_neabreath_spell;
const SpriteDirectionSteps textured_particle_direction_offsets = {{{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,-32},{0,-32},{32,-32}}};

/* Decrement the record counter, process update data, and flag depletion. */
void animate_sprite_until_countdown_expires(OffsetPalettedSpriteBody *record_data, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 remaining;

    (&textured_effect_update_flag)[0] = 1;
    remaining = --record_data->remaining;
    advance_sprite_animation_and_textures(sprite);
    if (record_data->remaining <= 0) {
        NODE_MARK_REMOVE(record_data);
    }
}


/* Creates and initializes an object at an offset from the supplied origin. */
void create_offset_paletted_sprite(ProjectileBurstImpactBody *unused_context, ObjectPosition *origin, SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z) {
    SpriteFrameState *asset;
    ObjectNodeHeader *object;
    s32 asset_param;
    s32 setup_mode;
    OffsetPalettedSpriteBody *body;
    ObjectPosition *position;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->remaining = 1;
        body->unk_04 = 1;
        object->update_callback = &animate_sprite_until_countdown_expires;
        register_node(object, project_sprite_chain);
        asset_param = BLEND_ADD_QUARTER;
        setup_mode = 2;
        asset = object->sprite;
        asset->tpage_abr = asset_param;
        asset->depth_bias = 0;
        asset->flags = asset->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        position = object->position;
        position->x.w.i = offset_x;
        position->y.w.i = offset_y;
        position->z.w.i = offset_z;
        position->x.w.i += origin->x.w.i;
        position->y.w.i += origin->y.w.i;
        position->z.w.i += origin->z.w.i;
        asset = object->sprite;
        asset->scale_x = asset->scale_y = ONE / 4;
        asset->color.c.r = asset->color.c.g = asset->color.c.b = COLOR_NEUTRAL_LEVEL;
        asset->clut = CLUT_ID(240, 503);
        asset->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(asset, effect_sprite_sources, setup_mode);
    }
}

/*
 * Projects linked points and queues brightness-scaled shaded tiles and draw-mode packets for
 * depths below 0x1E0, then saves the packet cursor.
 */
s32 draw_shaded_point_chain(PointRecord *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite)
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

/*
 * Accumulate motion, process the update mode, and mark expired or flagged state.
 *
 * Effect record: the object header precedes it; velocity is added to position every frame.
 */
void move_and_animate_sprite_until_expired(MotionState *state, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 update_count;
    s32 more_updates;

    state->frames_left--;
    state->velocity_x = state->velocity_x + state->accel_x;
    state->velocity_y = state->velocity_y + state->accel_y;
    state->velocity_z = state->velocity_z + state->accel_z;
    position->x.v = position->x.v + state->velocity_x;
    position->y.v = position->y.v + state->velocity_y;
    textured_effect_update_flag = 1;
    position->z.v = position->z.v + state->velocity_z;

    switch (state->mode) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        break;
    case 1:
        if (state->period > 0) {
            update_count = 0;
            do {
                advance_sprite_animation_and_textures(sprite);
                update_count++;
                more_updates = update_count < state->period;
            } while (more_updates);
        }
        break;
    case 2:
        state->tick++;
        if (state->tick >= state->period) {
            advance_sprite_animation_and_textures(sprite);
            state->tick = 0;
        }
        break;
    default:
        break;
    }

    if (state->frames_left <= 0) {
        NODE_MARK_REMOVE(state);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(state);
    }
}


/* Applies randomized movement and reduces speed, setting flags when speed runs out. */
void advance_scattered_directional_particle(PointRecord *point, ObjectPosition *position)
{
    s32 delta_x;
    s32 delta_y;

    textured_effect_update_flag = 1;
    if (position->z.w.i < sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                           position->z.w.i + 2)) {
        delta_x = ((dir_step_x[point->direction] * point->brightness) << 10) +
            (rand() & 0xFFFF);
        position->x.v += delta_x;

        delta_y = ((dir_step_y[point->direction] * point->brightness) << 10) +
            (rand() & 0xFFFF);
        position->y.v += delta_y;
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Spawns an effect under its parent with random offsets of up to 31 per axis. The supplied offsets subtract half the jitter range. */
void spawn_scattered_point_particle(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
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
        spawned->update_callback = advance_scattered_directional_particle;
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
        register_node(spawned, draw_shaded_point_chain);
        fields->color = color;
    }
}

/* Advances the object cycle and position, flagging expiry or a flagged source. */
void cycle_moving_effect_phase(CyclingOffsetParticleBody *object, ObjectPosition *position, SpriteFrameState *sprite)
{
    textured_effect_update_flag = 1;
    object->frames_left--;

    if (++object->phase_ticks >= 2) {
        object->phase_ticks = 0;

        switch (object->phase) {
        case 0:
            object->phase = 1;
            object->part.u0 += 8;
            break;
        case 1:
            object->phase = 2;
            object->part.u0 += 8;
            break;
        case 2:
            object->phase = 0;
            object->part.u0 -= 16;
            break;
        }
    }

    position->z.v += object->velocity_z;

    if (object->frames_left <= 0) {
        NODE_MARK_REMOVE(object);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(object);
    }
}


/* Creates an effect at an offset from the source and initializes its state and appearance. */
void create_cycling_offset_particle(ObjectNodeHeader *source, s16 offset_x, s16 offset_y, s16 offset_z, s16 effect_value) {
    SpriteFrameState *render;
    SpritePartTexture *part;
    CyclingOffsetParticleBody *state;
    ObjectNodeHeader *effect;
    ObjectPosition *position;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        state = NODE_BODY(effect);
        state->frames_left = effect_value;
        state->velocity_z = (rand() & 0x1FFFF) + 0x10000;
        effect->update_callback = &cycle_moving_effect_phase;
        register_node(effect, project_sprite_chain);
        render = effect->sprite;
        render->flags = render->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        position = effect->position;
        position->x.w.i = source->position->x.w.i + offset_x;
        position->y.w.i = source->position->y.w.i + offset_y;
        position->z.w.i = source->position->z.w.i + offset_z;
        render = effect->sprite;
        render->scale_x = render->scale_y = ONE;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        part = &state->part;
        memcpy(part, &cycling_offset_particle_sprite_source, sizeof(*part));
        render->source = part;
    }
}

/* Advances the timer, ramps target values, and flags completion on timeout or target status. */
void grow_timed_sprite_effect(TimedSpriteImpactBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 timer;

    timer = body->timer + 2;
    textured_effect_update_flag = 1;
    body->timer = timer;
    if (timer < 40) {
        sprite->scale_x = timer * 204;
        sprite->scale_y = body->timer * 204;
    }
    if (body->timer >= 120) {
        NODE_MARK_REMOVE(body);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}


/* spell.phase of the spell with the burst. */
enum TexturedBurstSpellPhase {
    TEXTURED_BURST_BEGIN = 0,
    TEXTURED_BURST_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    TEXTURED_BURST_FLY = 2, /* fly to the target; at a wall or without a target go to the end */
    TEXTURED_BURST_DARKEN_TARGET = 3, /* turn the target blue: its red and green fall, its blue rises */
    TEXTURED_BURST_GROW = 4, /* let the burst grow */
    TEXTURED_BURST_SHRINK = 5, /* throw two particles a tick while the count runs down, then do the damage */
    TEXTURED_BURST_WAIT = 6, /* wait about 31 ticks: phase_ticks goes up twice a tick here */
    TEXTURED_BURST_FINISH = 8, /* wait until no part was updated, then remove */
};

/* Updates a projectile effect through travel, impact, particles, and cleanup. */
void update_neabreath_spell(ProjectileBurstImpactBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    SVECTOR offset;
    SpriteDirectionSteps velocity_table;
    ActorRecord *source;
    SpriteFrameState *target_graphics;
    ObjectNodeHeader *impact;
    s32 particle_index;
    ObjectNodeHeader *node_or_sprite;
    ObjectPosition *node_position;
    SpriteFrameState *source_sprite;
    ActorRecord *target;
    s32 tile_distance;
    s32 source_coord;

    source = effect->spell.caster;
    velocity_table = textured_particle_direction_offsets;
    node_or_sprite = NODE_HEADER(source);
    node_position = node_or_sprite->position;
    effect->phase_ticks++;

    switch (effect->spell.phase) {
    case TEXTURED_BURST_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->clut = CLUT_ID(240, 503);
        sprite->flags |= SPRITE_OWN_CLUT;
        effect->animation_tick = 0;
        select_record_entry_and_value(sprite, effect_sprite_sources, 2);
        textured_effect_update_flag = 1;
        effect->direction_index = FACING_DIRECTION(source->creature.facing);
        effect->spell.phase++;

    /* fallthrough */
    case TEXTURED_BURST_AT_CASTER:
        source_sprite = node_or_sprite->sprite;
        if ((get_sprite_attachment_vector(source_sprite->source, source_sprite, &offset, 0) != 0) ||
            (node_or_sprite->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i = node_position->x.w.i;
            motion->y.w.i = node_position->y.w.i;
            motion->z.w.i = node_position->z.w.i;

            if (!(node_or_sprite->sprite->flags & SPRITE_OFFSCREEN)) {
                motion->x.w.i += offset.vx;
                motion->y.w.i += offset.vy;
                motion->z.w.i += offset.vz;
            } else {
                motion->z.w.i -= 0x40;
            }

            if (*effect->spell.context & ACTION_SPELL_RELEASED) {
                if (!(effect->render_flags & 4)) {
                    register_node(NODE_HEADER(effect), project_sprite_chain);
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    effect->render_flags |= 4;
                }

                target = source->creature.target;
                if (target != 0) {
                    effect->target_height = target->creature.ground_height;
                    target_graphics = NODE_HEADER(source)->sprite;
                    effect->next_tile_x = target_graphics->tile_x + dir_step_x[effect->direction_index];
                    effect->next_tile_y = target_graphics->tile_y + dir_step_y[effect->direction_index];
                    tile_distance = source->creature.target_tile_x;
                    source_coord = target_graphics->tile_x;
                    if (tile_distance == source_coord) {
                        tile_distance = source->creature.target_tile_y;
                        source_coord = target_graphics->tile_y;
                    }
                    tile_distance -= source_coord;
                    if (tile_distance < 0) {
                        tile_distance = -tile_distance;
                    }
                    effect->steps_left = tile_distance * 2 - 1;
                } else {
                    u16 target_z;
                    target_z = source->creature.ground_height;
                    effect->steps_left = 8;
                    effect->target_height = target_z - 0x50;
                }

                motion->velocity_x.v = velocity_table.entries[effect->direction_index].x
                << 16;
                motion->velocity_y.v = velocity_table.entries[effect->direction_index].y
                << 16;
                motion->velocity_z.v =
                    ((effect->target_height << 16) - motion->z.v) /
                    effect->steps_left;
                effect->phase_ticks = 0;
                effect->spell.phase++;
                break;
            }
        }
        break;

    case TEXTURED_BURST_FLY:
    {
        ObjectPosition *target_position;

        if (is_over_floor_gap_without_target(motion->x.w.i, motion->y.w.i,
            motion->z.w.i, source->creature.target) != 0) {
            effect->spell.phase = TEXTURED_BURST_FINISH;
            effect->phase_ticks = 0;
            sprite->flags |= SPRITE_HIDDEN;
            break;
        }

        for (particle_index = 0; particle_index < 4; particle_index++) {
            spawn_scattered_point_particle(NODE_HEADER(effect), effect->direction_index, 0xF04040, (rand() & 0xFF) | 0x80, 0, 0, 0);
        }

        effect->steps_left--;
        if (effect->steps_left <= 0) {
            unlink_node(NODE_HEADER(effect));
            if (source->creature.target != 0) {
                effect->impact_step = 0;
                effect->spell.phase++;
                target_position = NODE_HEADER(source->creature.target)->position;
                motion->x.w.i = target_position->x.w.i;
                motion->y.w.i = target_position->y.w.i;
                motion->z.w.i = effect->target_height;
                source->creature.target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
                target_graphics = NODE_HEADER(source->creature.target)->sprite;
                target_graphics->color.c.r = COLOR_NEUTRAL_LEVEL;
                target_graphics->color.c.g = COLOR_NEUTRAL_LEVEL;
                target_graphics->color.c.b = COLOR_NEUTRAL_LEVEL;
                start_camera_shake(4, 8);
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);

                impact = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (impact != 0) {
                    SpriteFrameState *impact_sprite;

                    impact->update_callback = grow_timed_sprite_effect;
                    register_node(impact, draw_linked_sprites_clipped);
                    node_or_sprite = (ObjectNodeHeader *)impact->sprite;
                    impact_sprite = (SpriteFrameState *)node_or_sprite;
                    impact_sprite->tpage_abr = 0;
                    impact_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    node_position = impact->position;
                    node_position->x.w.i = motion->x.w.i;
                    node_position->y.w.i = motion->y.w.i;
                    node_position->z.v = motion->z.v;
                    node_or_sprite = (ObjectNodeHeader *)impact->sprite;
                    impact_sprite = (SpriteFrameState *)node_or_sprite;
                    impact_sprite->source = projectile_impact_sprite_source;
                    impact_sprite->color.c.r = impact_sprite->color.c.g = impact_sprite->color.c.b =
                        COLOR_NEUTRAL_LEVEL;
                    impact_sprite->scale_x = impact_sprite->scale_y = 1;
                    impact_sprite->flags ^= (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    node_position->z.w.i = source->creature.target->creature.ground_height;
                }
                motion->z.w.i = source->creature.target->creature.ground_height;
            } else {
                effect->spell.phase = TEXTURED_BURST_FINISH;
                effect->phase_ticks = 0;
                sprite->color.c.b = 0;
                sprite->color.c.g = 0;
                sprite->color.c.r = 0;
            }
            break;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;

        create_offset_paletted_sprite(effect, motion, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8, (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, motion, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8, (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, motion, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8, (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, motion, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8, (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, motion, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8, (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, motion, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8, (rand() & 0xF) - 8);
        break;
    }

    case TEXTURED_BURST_DARKEN_TARGET:
    {
        effect->impact_step += 2;
        target_graphics = NODE_HEADER(source->creature.target)->sprite;
        target_graphics->color.c.b = effect->impact_step * 3 - 0x70;
        target_graphics->color.c.g = 0x70 - effect->impact_step * 3;
        target_graphics->color.c.r = 0x70 - effect->impact_step * 3;
        if (effect->impact_step >= 0x24) {
            effect->impact_step = 0;
            effect->phase_ticks = 0;
            effect->spell.phase++;
            break;
        }
        break;
    }

    case TEXTURED_BURST_GROW:
    {
        SpriteFrameState *particle_sprite;

        for (particle_index = 0; particle_index < 2; particle_index++) {
            create_cycling_offset_particle(NODE_HEADER(effect), (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                -(effect->impact_step * 2) + 0x10, 0x1E);
        }

        particle_index = effect->impact_step & 3;
        impact = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (impact != 0) {
            MotionState *particle = NODE_BODY(impact);

            particle->frames_left = 0x1E;
            impact->update_callback = move_and_animate_sprite_until_expired;
            register_node(impact, project_sprite_chain);
            particle_sprite = impact->sprite;
            particle_sprite->tpage_abr = 0;
            particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            node_position = impact->position;
            node_position->x.w.i = motion->x.w.i + ((rand() & 0xF) - 8);
            node_position->y.w.i = motion->y.w.i + ((rand() & 0xF) - 8);
            if (rand() & 1) {
                particle_sprite->flags |= SPRITE_FLIP_X;
            }

            switch (particle_index) {
            case 0:
                node_position->y.w.i = motion->y.w.i + 8;
                particle_sprite->depth_bias = 7;
                break;
            case 1:
                node_position->x.w.i = motion->x.w.i - 8;
                particle_sprite->depth_bias = 7;
                break;
            case 2:
                node_position->x.w.i = motion->x.w.i + 8;
                particle_sprite->depth_bias = 7;
                break;
            case 3:
                node_position->y.w.i = motion->y.w.i - 8;
                particle_sprite->depth_bias = -7;
                break;
            }

            node_position->z.v = motion->z.v;

            particle_sprite = impact->sprite;
            particle_sprite->scale_x = effect->impact_step * 0xAA;
            particle_sprite->scale_y = effect->impact_step * 0xCC;
            particle_sprite->color.c.r = particle_sprite->color.c.g = particle_sprite->color.c.b =
                COLOR_NEUTRAL_LEVEL;
            select_record_entry_and_value(particle_sprite, countdown_sprite_entries, 0);
        }

        effect->impact_step += 2;
        if (effect->impact_step >= 0x3D) {
            effect->impact_step = 0x28;
            effect->spell.phase++;
            break;
        }
        break;
    }

    case TEXTURED_BURST_SHRINK:
    {
        for (particle_index = 0; particle_index < 2; particle_index++) {
            create_cycling_offset_particle(NODE_HEADER(effect), (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                -0x20 - (rand() & 0x3F), 0x1E);
        }

        effect->impact_step -= 2;
        if (effect->impact_step <= 0) {
            effect->impact_step = 0;
            effect->phase_ticks = 0;
            effect->spell.phase++;
            source->creature.target->creature.state_flags ^= ACTOR_NO_STATUS_TINT;
            target_graphics = NODE_HEADER(source->creature.target)->sprite;
            target_graphics->color.c.r = COLOR_NEUTRAL_LEVEL;
            target_graphics->color.c.g = COLOR_NEUTRAL_LEVEL;
            target_graphics->color.c.b = COLOR_NEUTRAL_LEVEL;
            apply_attack_power_and_element_effects(source->creature.target, 0x10, effect->spell.variant, ACTOR_ELEMENT_WATER,
                effect->direction_index << 9, source, 2);
        }
        break;
    }

    case TEXTURED_BURST_WAIT:
    {
        effect->phase_ticks++;
        if (effect->phase_ticks >= 0x3D) {
            effect->spell.phase = TEXTURED_BURST_FINISH;
            effect->phase_ticks = 0x1E;
        }
        break;
    }

    case TEXTURED_BURST_FINISH:
    {
        effect->phase_ticks++;
        if (effect->phase_ticks >= 0x1F) {
            effect->phase_ticks--;
            if (textured_effect_update_flag == 0) {
                g_dungeon_status.active_actor = 0;
                NODE_HEADER(effect)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            } else {
                textured_effect_update_flag = 0;
            }
        }
        break;
    }
    }

    advance_sprite_animation_and_textures(sprite);
    if (effect->animation_tick++ >= 5) {
        select_record_entry_and_value(sprite, effect_sprite_sources, 2);
        effect->animation_tick = 0;
    }
}
