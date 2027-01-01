/* Dearock sends three spinning sprites toward the tile ahead of the player and raises a wall of fire if the tile and actor limit allow it. */
#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/audio_commands.h"
#include "shared/monster_ids.h"
#include "dungeon/spell/dearock.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "slus.h"
#include "shared/object_flags.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "engine/entity.h"
void (*const dearock_entry)(LaunchedProjectileSpellBody *, ObjectPosition *, SpriteFrameState *) = update_dearock_spell;

/* Move and spin the sprite, doubling its upward speed on the first eight ticks. Mark it for removal once the timer
 * exceeds the limit. */
void spin_sprite_and_accelerate_upward(AcceleratingSpinSpriteBody *spin, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    spin->spell->child_updates++;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    if (spin->timer < 8) {
        position->velocity_z.v *= 2;
    }
    position->z.v += position->velocity_z.v;
    sprite->angle_z += 0x300;
    spin->timer++;
    if (spin->limit < spin->timer) {
        NODE_MARK_REMOVE(spin);
    }
}

/* Create an object with a randomly rotated sprite and initialize its copied data. */
ObjectNodeHeader *create_randomly_rotated_sprite_object(LaunchedProjectileSpellBody *spell, ObjectPosition *origin,
                                                        s16 tick_limit) {
    ObjectNodeHeader *obj;
    AcceleratingSpinSpriteBody *spin;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    s32 random_rotation;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = spin_sprite_and_accelerate_upward;
        spin = NODE_BODY(obj);
        spin->spell = spell;
        spin->timer = 0;
        spin->limit = tick_limit;

        sprite = obj->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->source = accelerating_spin_sprite_source;
        random_rotation = rand();
        sprite->angle_z = random_rotation % ANGLE_FULL_TURN;
        sprite->scale_x = sprite->scale_y = ONE / 2;

        register_node(obj, project_sprite_chain);
        position = obj->position;
        *position = *origin;
        position->velocity_z.v = WORLD_UNITS(-1);
        return obj;
    }
    return NULL;
}

/* Moves a sprite vertically, doubling its speed after each of the first seven updates, and removes it past its limit.
 * Counts it as the spell's live child. */
void accelerate_and_expire_animated_sprite(DearockChildBody *step_state, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    LaunchedProjectileSpellBody *owner;
    s32 current_z;
    s32 velocity_z;

    owner = step_state->counter_state;
    owner->child_updates += 1;
    step_state->update_count++;

    current_z = position->z.v;
    velocity_z = position->velocity_z.v;
    position->z.v = current_z + velocity_z;
    if (step_state->update_count < 8) {
        position->velocity_z.v *= 2;
    }

    if (step_state->update_count == step_state->update_limit) {
        sprite->scale_y >>= 1;
    }

    advance_sprite_animation_and_textures(sprite);

    if (step_state->update_count > step_state->update_limit) {
        NODE_MARK_REMOVE(step_state);
    }
}

/* Creates a sprite object with initialized state and a copied, adjusted transform. */
ObjectNodeHeader *create_vertical_acceleration_sprite(LaunchedProjectileSpellBody *owner,
                                                      ObjectPosition *source_transform, s16 update_limit) {
    ObjectPosition *transform;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    DearockChildBody *body;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = accelerate_and_expire_animated_sprite;
        body = NODE_BODY(object);
        body->counter_state = owner;
        body->update_count = 0;
        body->update_limit = update_limit;
        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, wall_of_fire_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        register_node(object, project_sprite_chain);
        transform = object->position;
        *transform = *source_transform;
        transform->velocity_z.v = WORLD_UNITS(1);
        transform->z.v += WORLD_UNITS(-767);
        return object;
    }
    return NULL;
}

   /* Count this effect as alive and remove it when it reaches its frame limit. */
void expire_counted_child_effect(DearockChildBody *counter_state) {
    counter_state->counter_state->child_updates++;
    counter_state->update_count++;
    if (counter_state->update_count >= counter_state->update_limit) {
        NODE_MARK_REMOVE(counter_state);
    }
}

/* Draw a red ring around the effect center using eight projected polylines. */
s32 draw_expanding_red_ring(DearockChildBody *effect, ObjectPosition *position,
                            SpriteFrameState *unused_sprite) {
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    GpuContext *initial_context;
    s32 frame;
    s32 end_y_offset;
    s32 radius;
    s32 segment;
    s32 angle_step;
    GameWork *game_work;

    game_work = &g_game_work;
    initial_context = game_work->draw_buffer;
    scratch->ordering_table = &initial_context->orderTag[GPU_ORDER_DEPTH_BASE];
    for (;;) {
        ObjectNodeHeader *next_effect;

        frame = effect->update_count;
        scratch->vertices[0].vz = scratch->vertices[1].vz =
            scratch->vertices[2].vz = position->z.w.i;
        radius = (s16)((frame + 1) << 5);

        angle_step = 0x100;

        for (segment = 0; segment < 8; segment++) {
            SVECTOR *start_vertex;
            SVECTOR *mid_vertex;
            SVECTOR *end_vertex;
            s32 *screen_start;
            GpuContext *render_context;
            s32 end_y_scaled;
            ThreePointLinePacket *polyline;
            s32 start_angle;
            s32 segment_angle;
            s32 start_step_index;
            s32 mid_angle;
            s32 end_angle;
            s32 fade_frame;
            s32 x_trig;

            render_context = game_work->draw_buffer;
            polyline = render_context->packetCursor;
            render_context->packetCursor = polyline + 1;
            polyline->tag.len = GPU_LINE_F3_LENGTH;
            polyline->code = GPU_LINE_F3;
            polyline->terminator = GPU_LINE_END;
            polyline->code |= GPU_CODE_SEMI_TRANS;
            segment_angle = angle_step << 1;
            start_angle = segment * segment_angle;
            fade_frame = effect->update_count;
            polyline->g = 0;
            polyline->b = 0;
            polyline->r =
                (-0x80 - (fade_frame << 4));

            x_trig = rsin(start_angle);

            start_step_index = segment * 2;
            mid_angle = (start_step_index + 1) * angle_step;
            scratch->vertices[0].vx = (position->x.w.i +
                                       (((x_trig >> 4) * radius) >> 8));
            x_trig = rsin(mid_angle);

            end_angle = (start_step_index + 2) * angle_step;
            scratch->vertices[1].vx = (position->x.w.i +
                                       (((x_trig >> 4) * radius) >> 8));
            scratch->vertices[2].vx = (position->x.w.i +
                                       (((rsin(end_angle) >> 4) * radius) >> 8));
            scratch->vertices[0].vy = (position->y.w.i +
                                       (((rcos(start_angle) >> 4) * radius) >> 8));
            scratch->vertices[1].vy = (position->y.w.i +
                                       (((rcos(mid_angle) >> 4) * radius) >> 8));

            end_y_scaled = (rcos(end_angle) >> 4) * radius;
            end_y_offset = end_y_scaled >> 8;
            scratch->vertices[2].vy = position->y.w.i + end_y_offset;

            start_vertex = &scratch->vertices[0];
            mid_vertex = &scratch->vertices[1];
            end_vertex = &scratch->vertices[2];
            screen_start = &scratch->screen[0].word;
            scratch->ot_index = RotAverage3(
                start_vertex, mid_vertex, end_vertex, screen_start, &scratch->screen[1].word, &scratch->screen[2].word,
                &scratch->depth_cue, &scratch->gte_flag);

            polyline->x0 = scratch->screen[0].parts.x;
            polyline->y0 = scratch->screen[0].parts.y;
            polyline->x1 = scratch->screen[1].parts.x;
            polyline->y1 = scratch->screen[1].parts.y;
            polyline->x2 = scratch->screen[2].parts.x;
            polyline->y2 = scratch->screen[2].parts.y;

            if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {
                GpuContext *draw_context;
                DR_MODE *draw_mode_packet;

                addPrim(scratch->ordering_table + scratch->ot_index, polyline);

                draw_context = game_work->draw_buffer;
                draw_mode_packet = draw_context->packetCursor;
                draw_context->packetCursor = draw_mode_packet + 1;
                SetDrawMode(draw_mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0),
                            NULL);

                addPrim(scratch->ordering_table + scratch->ot_index, draw_mode_packet);
            }
        }

        next_effect = NODE_HEADER(effect)->chain_next;
        if (next_effect == NULL) {
            break;
        }
        effect = NODE_BODY(next_effect);
        position = next_effect->position;
    }
    return 0;
}

/* Creates a red ring at the origin, moved in z by z_offset, that lives for frame_limit updates. */
ObjectNodeHeader *create_timed_red_ring(LaunchedProjectileSpellBody *owner, ObjectPosition *origin, s16 frame_limit,
                                        s16 z_offset) {
    ObjectNodeHeader *object;
    DearockChildBody *body;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);

    if (object != NULL) {
        object->update_callback = expire_counted_child_effect;
        body = NODE_BODY(object);
        body->counter_state = owner;
        body->update_count = 0;
        body->update_limit = frame_limit;
        position = object->position;
        *position = *origin;
        position->z.w.i += z_offset;
        register_node(object, draw_expanding_red_ring);
    } else {
        return NULL;
    }
    return object;
}
   /* Animates the burst, adds a red ring on each of the first four updates and removes it past its limit. */
void animate_sprite_and_emit_red_rings(DearockChildBody *body, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    s16 frame;
    LaunchedProjectileSpellBody *owner;

    owner = body->counter_state;
    owner->child_updates++;
    body->update_count++;
    advance_sprite_animation_and_textures(sprite);
    frame = body->update_count;
    if (frame < 5) {
        create_timed_red_ring(body->counter_state, position, 8, (frame * 16) - 64);
    }
    if (body->update_count > body->update_limit) {
        NODE_MARK_REMOVE(body);
    }
}

   /* Count this sprite as alive, raise it by four units and remove it when its animation ends. */
void step_sprite_height_and_animation(DearockChildBody *body, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    body->counter_state->child_updates++;
    position->z.w.i -= 4;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Spawns a primary effect and eight randomly offset particles from the supplied data. */
void create_animated_sprite_burst(LaunchedProjectileSpellBody *source, ObjectPosition *origin, s16 update_limit) {
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    DearockChildBody *body;
    s32 brightness;
    s32 particle_index;
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        body = NODE_BODY(effect);
        effect->update_callback = animate_sprite_and_emit_red_rings;
        body->counter_state = source;
        body->update_count = 0;
        body->update_limit = update_limit;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, wall_of_fire_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        *position = *origin;
        create_timed_red_ring(source, position, 8, -64);
    }
    for (particle_index = 0; particle_index < 8; particle_index++) {
        effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        body = NODE_BODY(effect);
        if (effect != NULL) {
            effect->update_callback = step_sprite_height_and_animation;
            brightness = COLOR_NEUTRAL_LEVEL;
            body->counter_state = source;
            body->update_count = 0;
            body->update_limit = update_limit;
            sprite = effect->sprite;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
            select_record_entry_and_value(sprite, &animated_sprite_burst_frames, 0);
            sprite->scale_x = sprite->scale_y = ONE / 2;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->tpage_abr |= BLEND_ADD_QUARTER;
            register_node(effect, project_sprite_chain);
            position = effect->position;
            *position = *origin;
            position->x.w.i += (rsin(rand()) * 2) >> 8;
            position->y.w.i += (rcos(rand()) * 2) >> 8;
        }
    }
}

/* spell.phase of the Dearock spell, which puts a Wall of Fire on the tile ahead of the player. */
enum WallOfFireSpellPhase {
    WALL_OF_FIRE_SPELL_BEGIN = 0, /* set up, turn the caster toward the tile ahead of the player */
    WALL_OF_FIRE_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then choose the tile */
    WALL_OF_FIRE_SPELL_FLY = 2, /* fly to the tile */
    WALL_OF_FIRE_SPELL_LAND = 3, /* wait eight ticks, then play the CD cue */
    WALL_OF_FIRE_SPELL_BURST = 4, /* wait five ticks, then create the burst */
    WALL_OF_FIRE_SPELL_CREATE_ACTOR = 5, /* wait 17 ticks, then create the actor */
    WALL_OF_FIRE_SPELL_WAIT_PARTS = 6, /* wait until no part is left, then remove */
    WALL_OF_FIRE_SPELL_FLY_IN_VAIN = 7, /* fly there without creating an actor: the tile cannot take one, or the limit is reached */
};

/* Runs the fire wall spell: flies to the tile ahead of the player and raises a wall of fire there, unless the tile
 * cannot take one or the limit is reached. */
void update_dearock_spell(LaunchedProjectileSpellBody *effect_state, ObjectPosition *position,
                          SpriteFrameState *sprite) {
    ActorRecord *owner;
    ObjectNodeHeader *owner_header;
    SpriteFrameState *owner_sprite;
    ObjectPosition *owner_motion;
    LaunchedEffectScratch scratch;
    SpriteFrameState *player_tile;
    s32 target_z;
    s32 state_id;
    s32 source_z;
    ObjectPosition *target_pos;
    ActorRecord *spawned_actor;
    SpriteFrameState *aiming_sprite;
    u32 player_direction;
    ActorRecord *height_node;

    effect_state->timer++;
    state_id = effect_state->spell.phase;
    owner = effect_state->spell.caster;
    switch (state_id) {
    case WALL_OF_FIRE_SPELL_BEGIN:
        player_tile = &reference_tile_object;
        aiming_sprite = NODE_HEADER(owner)->sprite;
        player_direction = FACING_DIRECTION(primary_actor_record->creature.facing);

        owner->creature.facing = get_rounded_facing_and_rounding_flag(
            aiming_sprite->tile_x, aiming_sprite->tile_y,
            player_tile->tile_x + dir_step_x[player_direction],
            player_tile->tile_y + dir_step_y[player_direction], &scratch.facing_flags);
        effect_state->timer = 0;
        effect_state->spell.phase++;
        effect_state->direction = FACING_DIRECTION(owner->creature.facing);
        effect_state->spawn_kind = WALL_SPAWN_NONE;
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case WALL_OF_FIRE_SPELL_AT_CASTER:
        owner_header = NODE_HEADER(owner);
        owner_sprite = owner_header->sprite;
        if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &scratch.probe, 0) == NULL) {
            if (!(owner_header->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }
        owner_motion = owner_header->position;
        position->x.w.i = owner_motion->x.w.i;
        position->y.w.i = owner_motion->y.w.i;
        source_z = (u16)owner_motion->z.w.i;
        position->z.w.i = source_z;
        if (!(owner_header->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += scratch.probe.vx;
            position->y.w.i += scratch.probe.vy;
            position->z.w.i += scratch.probe.vz;
        } else {
            position->z.w.i = source_z - 64;
        }
        if (!(*effect_state->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        target_pos = &scratch.target;
        /* BUG: `|` where `&` was meant, so the test is always true and the flag is never
         * consulted. Retail compiles it as written. */
        if ((owner_header->flags | NODE_EFFECT_STRUCK) != 0) {
            ActorRecord *direction_node = primary_actor_record;

            effect_state->tile_x =
                reference_tile_object.tile_x + dir_step_x[FACING_DIRECTION(direction_node->creature.facing)];
            effect_state->tile_y =
                reference_tile_object.tile_y + dir_step_y[FACING_DIRECTION(direction_node->creature.facing)];
        } else {
            effect_state->tile_x = reference_tile_object.tile_x + dir_step_x[effect_state->direction];
            effect_state->tile_y = reference_tile_object.tile_y + dir_step_y[effect_state->direction];
        }

        target_pos->x.w.i = tile_center(effect_state->tile_x);
        height_node = primary_actor_record;
        target_pos->y.w.i = tile_center(effect_state->tile_y);
        target_pos->z.w.i = height_node->creature.ground_height - HEIGHT_STEP;
        target_pos->z.w.i = get_surface_height_at_record(target_pos);
        effect_state->surface_height = target_pos->z.w.i;
        get_offset_map_cell_value_and_flags(effect_state->tile_x - 1, effect_state->tile_y, MAP_DIR_POS_X,
                                            &scratch.map_flags);
        if ((scratch.map_flags & TILE_OCCUPANT_COUNT_MASK) != 0 ||
            (target_z = target_pos->z.w.i) > TERRAIN_NO_FLOOR ||
            is_position_blocked_or_without_floor(target_pos->x.w.i, target_pos->y.w.i, target_z) != 0 ||
            increment_bounded_counter() == 0) {
            effect_state->spell.phase = WALL_OF_FIRE_SPELL_FLY_IN_VAIN;
        } else {
            /* BUG: `|` where `&` was meant, so the test is always false and the flag is never
             * consulted. Retail compiles it as written. */
            if ((owner_header->flags | NODE_EFFECT_STRUCK) == 0) {
                effect_state->spawn_kind = WALL_SPAWN_OTHER_SIDE;
            } else {
                effect_state->spawn_kind = WALL_SPAWN_PLAYER_SIDE;
            }
            effect_state->spell.phase++;
        }

        /* The probe records travel distances even though the flight lasts a fixed 12 ticks. */
        scratch.probe.vx = abs(target_pos->x.w.i - position->x.w.i);
        scratch.probe.vy = abs(target_pos->y.w.i - position->y.w.i);
        scratch.probe.vz = abs(target_pos->z.w.i - position->z.w.i);
        effect_state->duration = 12;
        position->velocity_x.v = (target_pos->x.v - position->x.v) / effect_state->duration;
        position->velocity_y.v = (target_pos->y.v - position->y.v) / effect_state->duration;
        position->velocity_z.v = (target_pos->z.v - position->z.v) / effect_state->duration;
        create_randomly_rotated_sprite_object(effect_state, position, effect_state->duration);
        create_randomly_rotated_sprite_object(effect_state, position, effect_state->duration);
        create_randomly_rotated_sprite_object(effect_state, position, effect_state->duration);
        effect_state->timer = 0;
        break;

    case WALL_OF_FIRE_SPELL_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (effect_state->timer < effect_state->duration) {
            break;
        }
        create_vertical_acceleration_sprite(effect_state, position, 12);
        effect_state->timer = 0;
        effect_state->spell.phase++;
        break;

    case WALL_OF_FIRE_SPELL_LAND:
        if (effect_state->timer < 8) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect_state->timer = 0;
        effect_state->spell.phase++;
        break;

    case WALL_OF_FIRE_SPELL_BURST:
        if (effect_state->timer < 5) {
            break;
        }
        create_animated_sprite_burst(effect_state, position, 16);
        start_camera_shake(8, 36);
        effect_state->timer = 0;
        effect_state->spell.phase++;
        break;

    case WALL_OF_FIRE_SPELL_CREATE_ACTOR:
        if (effect_state->timer < 17) {
            break;
        }
        if (effect_state->spawn_kind != WALL_SPAWN_NONE) {
            s32 rolled_hp;
            s16 capped_hp;
            u32 spell_variant;
            s32 variation;

            spawned_actor = spawn_wall_of_fire(effect_state->spawn_kind, effect_state->tile_x, effect_state->tile_y,
                                               effect_state->surface_height);
            init_monster_from_stats(spawned_actor, MONSTER_WALL_OF_FIRE);
            variation = generate_random_value();
            spell_variant = effect_state->spell.variant;
            rolled_hp = spell_variant >> 1;
            rolled_hp += spell_variant << 1;
            rolled_hp += variation & 3;
            rolled_hp += 16;
            capped_hp = rolled_hp;
            if (rolled_hp >= SPELL_WALL_HP_OVERFLOW) {
                capped_hp = SPELL_WALL_HP_MAX;
            }
            spawned_actor->creature.hp = capped_hp;
            spawned_actor->creature.max_hp = capped_hp;
        }
        effect_state->timer = 0;
        effect_state->spell.phase++;
        break;

    case WALL_OF_FIRE_SPELL_WAIT_PARTS:
        if (effect_state->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(effect_state);
        break;

    case WALL_OF_FIRE_SPELL_FLY_IN_VAIN:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        if (effect_state->timer >= effect_state->duration) {
            effect_state->spell.phase = WALL_OF_FIRE_SPELL_WAIT_PARTS;
            effect_state->timer = 0;
        }
    }

    effect_state->child_updates = 0;
}
