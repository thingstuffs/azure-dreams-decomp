#ifndef DUNGEON_MONSTER_SPELL_TURN_H
#define DUNGEON_MONSTER_SPELL_TURN_H

#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/status.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/system.h"
#include "engine/cd.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "sdk/abs.h"
#include "sdk/rand.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/def_table.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/turn_handler.h"
#include "sdk/libgte_matrix.h"

#define SPELL_POSE_END_FLAGS (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)

/* Only ordinary ability actions select slots 0 through 2. ID zero marks an empty slot.
 * The effect uses both the ID and the effective level. */
static __inline__ ActorAbility *spell_slot(ActorRecord *actor, s32 action) {
    switch (action) {
    case TURN_ACTION_ABILITY_3: return &actor->creature.abilities[2];
    case TURN_ACTION_ABILITY_2: return &actor->creature.abilities[1];
    case TURN_ACTION_ABILITY_1: return &actor->creature.abilities[0];
    default:                    return NULL;
    }
}

/* Reads side and action. Writes ability and sets combined (initially zero) for a joint cast.
 * An action that is no spell gives a null ability, which no caller tests. */
#define SELECT_SPELL_ABILITY(actor, ability, combined) {                                 \
    if ((actor)->creature.state_flags & ACTOR_PLAYER_SIDE) {                                          \
        switch ((actor)->creature.action_flags & ACTOR_ACTION_CODE_MASK) {                        \
        case TURN_ACTION_COMBINED_3:                                                     \
            (combined) = SPELL_CAST_COMBINED; /* fall through */                                           \
        case TURN_ACTION_ABILITY_3:                                                      \
            (ability) = &(actor)->creature.abilities[2];                                          \
            break;                                                                       \
        case TURN_ACTION_COMBINED_2:                                                     \
            (combined) = SPELL_CAST_COMBINED; /* fall through */                                           \
        case TURN_ACTION_ABILITY_2:                                                      \
            (ability) = &(actor)->creature.abilities[1];                                          \
            break;                                                                       \
        case TURN_ACTION_COMBINED_1:                                                     \
            (combined) = SPELL_CAST_COMBINED; /* fall through */                                           \
        case TURN_ACTION_ABILITY_1:                                                      \
            (ability) = &(actor)->creature.abilities[0];                                          \
            break;                                                                       \
        default:                                                                         \
            (ability) = NULL;                                                               \
            break;                                                                       \
        }                                                                                \
    } else {                                                                             \
        (ability) = spell_slot((actor), (actor)->creature.action_flags & ACTOR_ACTION_CODE_MASK); \
    }                                                                                    \
}

static __inline__ void copy_target_tile(ActorRecord *caster, SpriteFrameState *target_sprite) {
    caster->creature.target_tile_x = target_sprite->tile_x;
    caster->creature.target_tile_y = target_sprite->tile_y;
}

static __inline__ void scan_for_spell_target(ActorRecord *actor, SpriteFrameState *sprite) {
    actor->creature.target = scan_actor_along_heading(
        actor, sprite->tile_x, sprite->tile_y, actor->creature.facing, SPELL_CAST_SCAN_TILES);
    /* The scan can mark a blocked path with negative coordinates. */
    actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
    actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
}

/* The dispatcher passes the caster as both body (phase, timer, callback)
 * and actor (abilities, target, turn updates). */
static __inline__ void aim_spell(ActorRecord *body, ActorRecord *actor, SpriteFrameState *sprite,
                                 ActorAbility *ability, s16 combined) {
    SpriteFrameState *target_sprite;

    /* Clear the previous release before sharing these flags with the effect. */
    body->action_state_flags &= ~ACTION_SPELL_RELEASED;
    if (combined) {
        actor->creature.target = primary_actor_record;
        target_sprite = NODE_HEADER(actor->creature.target)->sprite;
        copy_target_tile(actor, target_sprite);
    } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
        /* A missing target leaves the previous tile untouched. */
        if (actor->creature.target == NULL) {
            return;
        }
        target_sprite = NODE_HEADER(actor->creature.target)->sprite;
        copy_target_tile(actor, target_sprite);
    } else {
        scan_for_spell_target(actor, sprite);
    }
}

/* The casts of Dreamin, Mandara, Maximum and Viper take a position snapshot that no effect reads. */
static __inline__ void copy_unused_spell_origin(ObjectPosition *position) {
    SVECTOR cast_origin;

    cast_origin.vx = position->x.w.i;
    cast_origin.vy = position->y.w.i;
    cast_origin.vz = position->z.w.i;
}

/* Stay in CAST if allocation fails or the spell code is still loading. */
static __inline__ s32 try_start_spell_effect(ActorRecord *body, ActorRecord *actor,
                                             ActorAbility *ability, s16 combined) {
    return create_actor_spell_effect(actor, ability, combined, &body->action_state_flags) != NULL;
}

static __inline__ void start_pose_with_sound(SpriteFrameState *sprite) {
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    play_sound_if_enabled(AUDIO_SPELL_CAST);
}

/* Go to the next phase only if the effect starts. The linked effect requests the cast
 * sound only if its node is allocated. */
static __inline__ void cast_with_linked_effect_and_advance(ActorRecord *body, ActorRecord *actor,
                                                   ActorAbility *ability, s16 combined) {
    if (!try_start_spell_effect(body, actor, ability, combined)) {
        return;
    }
    create_actor_linked_effect(actor);
    body->action_phase++;
}

/* Spell IDs cycle through three palettes for the two rows. */
static __inline__ void show_spell_rows(SVECTOR *origin, ActorAbility *ability) {
    create_two_row_object_group(origin, (ability->id - 1) % 3);
}

/* Go to the next phase only if the effect starts, else try again on the next tick. */
static __inline__ void cast_with_rows_and_advance(ActorRecord *body, ObjectPosition *position,
                                                      SpriteFrameState *sprite, ActorRecord *actor,
                                                      ActorAbility *ability, s16 combined) {
    SVECTOR cast_origin;

    cast_origin.vx = position->x.w.i;
    cast_origin.vy = position->y.w.i;
    cast_origin.vz = position->z.w.i;

    if (!try_start_spell_effect(body, actor, ability, combined)) {
        return;
    }
    start_pose_with_sound(sprite);
    show_spell_rows(&cast_origin, ability);
    body->action_phase++;
}

static __inline__ void stop_at_tile_center(ObjectPosition *position, SpriteFrameState *sprite) {
    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
}

static __inline__ void clear_target_tile_and_action(ActorRecord *actor) {
    actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
}

/* No effect will clear the active actor. An empty slot still costs one update. It also lowers
 * the player's count of joined attacks, which begin_actor_spell_action raises only for a
 * joint cast. */
static __inline__ void spend_empty_spell_turn(ObjectPosition *position, SpriteFrameState *sprite,
                                              ActorRecord *actor) {
    stop_at_tile_center(position, sprite);
    g_dungeon_status.active_actor = NULL;
    primary_actor_record->action_data.halves.high--;
    advance_status_timers(actor);
    actor->creature.pending_turn_updates--;
}

static __inline__ void return_from_empty_spell(ActorRecord *body, ActorRecord *actor,
                                               ActorActionHandler resume) {
    body->action_callback.handler = resume;
    clear_target_tile_and_action(actor);
}

static __inline__ void resume_pose_and_advance(ActorRecord *body, SpriteFrameState *sprite) {
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    body->action_phase++;
}

static __inline__ void resume_pose_with_sound_and_advance(ActorRecord *body,
                                                           SpriteFrameState *sprite) {
    resume_pose_and_advance(body, sprite);
    play_sound_if_enabled(AUDIO_SPELL_CAST);
}

/* The animation looped or ended, or the sprite was offscreen at its last projection. */
static __inline__ s32 spell_pose_ended(SpriteFrameState *sprite) {
    return sprite->flags & SPELL_POSE_END_FLAGS;
}

static __inline__ s32 spell_frame_stepped(SpriteFrameState *sprite) {
    return sprite->flags & SPRITE_ANIM_STEPPED;
}

static __inline__ void start_countdown_and_advance(ActorRecord *body, s16 ticks) {
    body->action_timer = ticks;
    body->action_phase++;
}

/* Release the spell when the countdown or the pose ends. */
static __inline__ void advance_spell_countdown(ActorRecord *body, SpriteFrameState *sprite) {
    if (--body->action_timer <= 0 || spell_pose_ended(sprite)) {
        body->action_state_flags |= ACTION_SPELL_RELEASED;
    }
}

static __inline__ void release_spell_and_advance(ActorRecord *body) {
    body->action_state_flags |= ACTION_SPELL_RELEASED;
    body->action_phase++;
}

static __inline__ void release_spell_and_hold(ActorRecord *body, SpriteFrameState *sprite,
                                              s16 hold_ticks) {
    sprite->flags |= SPRITE_ANIM_PAUSED;
    body->action_timer = hold_ticks;
    body->action_state_flags |= ACTION_SPELL_RELEASED;
}

static __inline__ void tick_spell_hold(ActorRecord *body, SpriteFrameState *sprite) {
    if (--body->action_timer <= 0) {
        body->action_timer = 0;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
    }
}

/* Release the spell when the pose steps to release_frame or ends, and pause the animation for hold_ticks,
 * this tick included. */
static __inline__ void advance_spell_pose(ActorRecord *body, SpriteFrameState *sprite,
                                          s8 release_frame, s16 hold_ticks) {
    /* An ended or offscreen pose can restart the hold on a later tick. */
    if ((sprite->frame_index == release_frame && spell_frame_stepped(sprite)) ||
        spell_pose_ended(sprite)) {
        release_spell_and_hold(body, sprite, hold_ticks);
    }

    tick_spell_hold(body, sprite);
}

/* Even effects that ignore the duration consume a roll for each particle. */
static __inline__ s16 roll_spell_particle_duration(void) {
    return (rand() & 0xFF) | 0x80;
}

/* An actor, node, effect or scene can hold the action slot. */
static __inline__ s32 action_slot_occupied(void) {
    return g_dungeon_status.active_actor != NULL;
}

/* The effect can finish before the hold expires. */
static __inline__ void clear_finished_spell_timer(ActorRecord *body) {
    if (!action_slot_occupied()) {
        body->action_timer = 0;
    }
}

static __inline__ void advance_spell_recovery(ActorRecord *body, SpriteFrameState *sprite) {
    clear_finished_spell_timer(body);
    tick_spell_hold(body, sprite);
}

/* Decrement the pending action count, restore the handler, then advance status timers
 * toward zero. Leave the sprite's pause flag alone. */
static __inline__ void return_to_turn_handler(ActorRecord *body, ActorRecord *actor,
                                              ActorActionHandler resume) {
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    body->action_callback.handler = resume;
    advance_status_timers(actor);
}

static __inline__ void clear_order_and_fade_cd(ActorRecord *actor) {
    clear_target_tile_and_action(actor);
    play_sound_if_enabled(AUDIO_FADE_CD_FAST);
}

/* Once the action slot is free, spend a turn update only if one remains. */
static __inline__ void finish_turn_spending_if_left(ActorRecord *body, SpriteFrameState *sprite,
                                                    ActorRecord *actor, ActorActionHandler resume) {
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    body->action_callback.handler = resume;
    advance_status_timers(actor);
    if (actor->creature.pending_turn_updates > 0) {
        actor->creature.pending_turn_updates--;
    }
    clear_order_and_fade_cd(actor);
}

/* These actions always spend an update, even when the counter is zero.
 * The steps of clear_order_and_fade_cd are written out, because the counter falls between them. */
static __inline__ void finish_turn_always_spending(ActorRecord *body, ActorRecord *actor,
                                                   ActorActionHandler resume) {
    return_to_turn_handler(body, actor, resume);
    actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
    actor->creature.pending_turn_updates--;
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    play_sound_if_enabled(AUDIO_FADE_CD_FAST);
}

#endif
