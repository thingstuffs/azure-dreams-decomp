#include "common.h"
#include "sdk/libc.h"
#include "shared/actor_action.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/spell_ids.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/monster/kraken.h"
#include "dungeon/monster/kraken_frames.h"
#include "dungeon/monster/spell_turn.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"

/* Kraken casts a spell, recoils from a hit and is defeated.
 *
 * Inferred to be one original file from its switch tables: they lie on the disc in the order of their routines,
 * and between two of them stands the filling word that the compiler writes only inside a file. */

/* Kraken casts with a second sprite and plays a recovery pose. */
void update_kraken_spell_cast(ActorRecord *body, ObjectPosition *position,
                              SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;
    BlockSpriteBody *visual = NODE_BODY(body->action_data.nodes[0]);
    SpriteFrameState *effect_sprite = visual->entries;

    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            visual->flags &= ~BLOCK_SPRITES_HIDDEN;
            SELECT_VIEW_FRAMES(effect_sprite, kraken_spell_effect_direction_frames, actor->creature.facing);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            create_two_effect_groups(position, sprite, actor, KRAKEN_SPELL_IMAGE_TICKS);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            start_countdown_and_advance(body, KRAKEN_SPELL_RELEASE_TICKS);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_kraken_turn);
        return;
    }

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_HELD_SPELL_RELEASE:
        advance_spell_countdown(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kraken_spell_finish_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        /* Going offscreen alone does not hide the child or switch the main frames. */
        if (sprite->frameTable != kraken_direction_frames && (sprite->flags & SPRITE_ANIM_DONE)) {
            visual->flags |= BLOCK_SPRITES_HIDDEN;
            body->tail.scratch.kraken.unk_A8 = 0;
            SELECT_VIEW_FRAMES(sprite, kraken_direction_frames, actor->creature.facing);
        }

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_kraken_turn);
        return;
    }
}

/* Apply Kraken's HP change and try to emit seven particles per slide update. If Kraken survives, return it to the
 * tile center and restore idle frames. */
void update_kraken_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectNodeHeader *particle;
    SpriteFrameState *particle_sprite;
    void (*particle_update)(KrakenParticleBody *, ObjectPosition *, SpriteFrameState *);
    s32 particle_or_dir_index;
    struct SpriteBundle **animation_resource;
    s16 state_timer;
    s32 velocity_x;
    s32 velocity_component;
    s32 speed_work;
    s32 flags_position_or_velocity;
    s32 clut;
    KrakenParticleBody *particle_work;

    if (body->action_phase == ACTOR_RECOIL_SLIDE) {
        particle_or_dir_index = 6;
        particle_update = update_linear_motion_effect;
        while (particle_or_dir_index >= 0) {
            particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                particle_work = NODE_BODY(particle);
                register_node(particle, project_sprite_chain);
                particle_sprite = particle->sprite;
                particle->update_callback = particle_update;

                particle->position->x.w.i =
                    position->x.w.i + (rand() & 0xF) - 8;
                particle->position->y.w.i =
                    position->y.w.i + (rand() & 0xF) - 8;
                particle->position->z.w.i =
                    position->z.w.i + (rand() & 0xF) - 8;

                particle->position->velocity_x.v =
                    ((rand() & 0xFF) - 0x80) << 10;
                particle->position->velocity_y.v =
                    ((rand() & 0xFF) - 0x80) << 10;
                particle->position->velocity_z.v = (-4 - (rand() & 3)) << 16;

                particle_work->lifetime = 10;
                animation_resource = sprite->animation_resource;
                flags_position_or_velocity = particle_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                particle_sprite->scale_x = particle_sprite->scale_y = ONE * 3 / 2;
                particle_sprite->animation_resource = animation_resource;
                particle_sprite->flags = flags_position_or_velocity;
                clut = sprite->clut;
                particle_sprite->tpage_abr = BLEND_ADD;
                particle_sprite->clut = clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
                select_sprite_entry(particle_sprite, KRAKEN_RECOIL_PARTICLE_GROUP, 0);
                particle_sprite->color.word = COLOR_NEUTRAL;
            }
            particle_or_dir_index--;
        }
    }

    particle_or_dir_index = FACING_DIRECTION(actor->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, kraken_hurt_direction_frames);
            break;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            break;
        }

        position->velocity_x.v = dir_step_x[particle_or_dir_index] << 18;
        position->velocity_y.v = dir_step_y[particle_or_dir_index] << 18;
        body->action_phase++;
        state_timer = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            state_timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = state_timer;
        velocity_x = position->velocity_x.v;
        position->velocity_x.v = velocity_x - velocity_x / 4;
        velocity_component = position->velocity_y.v;
        position->velocity_y.v = velocity_component - velocity_component / 4;
        break;

    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -= dir_step_x[particle_or_dir_index] << 14;
        position->velocity_y.v -= dir_step_y[particle_or_dir_index] << 14;
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else {
            if (sprite->flags & SPRITE_ANIM_DONE) {
                body->action_timer = RECOIL_WAIT_DONE;
            }
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            break;
        }
        if (actor->creature.hp == 0) {
            body->action_phase = ACTOR_HOP_DEFEAT_JUMP;
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, kraken_hurt_direction_frames);
            break;
        }
        body->action_timer = 8;
        body->action_phase++;
        break;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            speed_work = sprite->tile_x;
            flags_position_or_velocity = position->x.w.i;
            speed_work <<= TILE_SHIFT;
            flags_position_or_velocity -= TILE_SIZE / 2;
            speed_work -= flags_position_or_velocity;
            speed_work <<= 15;
            speed_work >>= 1;
            position->velocity_x.v = speed_work;

            speed_work = sprite->tile_y;
            flags_position_or_velocity = position->y.w.i;
            speed_work <<= TILE_SHIFT;
            flags_position_or_velocity -= TILE_SIZE / 2;
            speed_work -= flags_position_or_velocity;
            speed_work <<= 15;
            flags_position_or_velocity = position->velocity_x.v;
            speed_work >>= 1;
            position->velocity_y.v = speed_work;
            velocity_component = flags_position_or_velocity >> 1;
            flags_position_or_velocity += velocity_component;
            position->velocity_x.v = flags_position_or_velocity;
            flags_position_or_velocity = speed_work >> 1;
            speed_work += flags_position_or_velocity;
            position->velocity_y.v = speed_work;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            SELECT_VIEW_FRAMES(sprite, kraken_direction_frames, actor->creature.facing);
            if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
            }
            body->action_callback.handler = update_kraken_turn;
        }
    }
}

/* Advance an entity through motion, fading, and removal. */
void update_kraken_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 tile_mask;
    s32 velocity_x;
    s32 velocity_y;
    s32 direction;
    s32 property_flags;
    u32 phase;
    u32 tile_x;
    u32 tile_y;
    u8 brightness;

    phase = body->action_phase;
    direction = FACING_DIRECTION(actor->creature.movement_facing);
    velocity_x = dir_step_x[direction];
    velocity_y = dir_step_y[direction];
    switch (phase) {
    case ACTOR_HOP_DEFEAT_JUMP: {
        ActorRecord *entity_view = actor;
        u32 entity_flags;

        body->action_state_flags |= ACTION_NO_GRAVITY;
        entity_flags = (entity_view->creature.state_flags);
        entity_flags &= ~ACTOR_GROUNDED;
        entity_flags &= ~ACTOR_HOVERING;
        entity_view->creature.state_flags = entity_flags;
        position->velocity_x.v = velocity_x << 16;
        position->velocity_y.v = velocity_y << 16;
        position->velocity_z.v = WORLD_UNITS(-12);
        body->action_phase++;
    }
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_FALL:
        position->velocity_z.v += WORLD_UNITS(7) / 4;
        if (sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i) >= TERRAIN_NO_FLOOR) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        }
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_ANNOUNCE:
        property_flags = actor->creature.property_flags;
        if (property_flags & ACTOR_PARTY_MEMBER) {
            if (!(property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(actor);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_PLAY_OUT:
        position->velocity_z.v += WORLD_UNITS(7) / 4;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        body->action_timer = COLOR_NEUTRAL_LEVEL;
        body->action_phase++;
        return;
    case ACTOR_HOP_DEFEAT_FADE_OUT: {
        ActorRecord *entity_view = actor;
        entity_view->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        brightness = body->action_timer;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        body->action_timer -= 24;
        if (body->action_timer >= 24) {
            return;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(actor);
        detach_record_and_update_slot_state(actor);
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity_view->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
        return;
    }
    }
}
