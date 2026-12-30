#ifndef DUNGEON_MONSTER_TURN_HANDLER_H
#define DUNGEON_MONSTER_TURN_HANDLER_H

#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/direction.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "dungeon/actor/lifecycle.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/item.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/player/object/experience.h"
#include "dungeon/monster/action_entries.h"

/* One update of a monster that is not busy with an action. Every handler asks in the same
 * order: a queued path to follow, no MP left, asleep, pushed, idle pose, hurt, lifted, a level
 * to gain, a turn due. An idle enemy can face an adjacent player if room and status checks allow it.
 * The headline of a member names only what is special to its monster.
 *
 * The driver passes the same record as body for action state and actor for
 * status, facing and orders. A queued move takes priority even at zero MP. */
static __inline__ void follow_turn_path(ActorRecord *body, ObjectPosition *position,
                                        SpriteFrameState *sprite, ActorRecord *actor,
                                        ActorActionHandler advance_path) {
    body->action_id = ACTOR_STATE_NO_OP;
    advance_path(body, position, sprite, actor);
}

/* Enter the requested sleep phase without changing the current frames. */
static __inline__ void hold_sleep(ActorRecord *body, ActorRecord *actor, u8 phase) {
    body->action_id = ACTOR_STATE_ASLEEP;
    body->action_phase = phase;
    body->action_callback.handler = NULL;
    actor->creature.state_flags &= ~ACTOR_HOVERING;
}

/* Keep the current frame if the table is already in use. */
static __inline__ void select_view_frames_if_changed(SpriteFrameState *sprite,
                                                     const ActorRecord *actor, u8 *frames) {
    if (sprite->frameTable != frames) {
        SELECT_VIEW_FRAMES(sprite, frames, actor->creature.facing);
    }
}

static __inline__ void restore_ground_idle(ActorRecord *body, SpriteFrameState *sprite,
                                           const ActorRecord *actor, u8 *idle_frames) {
    select_view_frames_if_changed(sprite, actor, idle_frames);
    body->action_id = ACTOR_STATE_NO_OP;
}

/* The caller sets the ticks of the idle and ACTOR_STATE_NO_OP. */
static __inline__ void begin_timed_idle(ActorRecord *body, SpriteFrameState *sprite,
                                        const ActorRecord *actor, u8 *idle_frames) {
    select_view_frames_if_changed(sprite, actor, idle_frames);
    body->action_count = 0;
}

static __inline__ void restore_ground_motion(ActorRecord *body) {
    body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
}

static __inline__ void mark_idle(ActorRecord *body) {
    if (body->action_id != ACTOR_STATE_NO_OP) {
        body->action_id = ACTOR_STATE_NO_OP;
    }
}

static __inline__ void start_hover_frames(SpriteFrameState *sprite, const ActorRecord *actor,
                                          u8 *idle_frames) {
    SELECT_VIEW_FRAMES(sprite, idle_frames, actor->creature.facing);
    sprite->frame_ticks = 1; /* Advance on the next animation step. */
}

/* Leave the fractional part of the bob offset intact. */
static __inline__ void reset_bob(ActorRecord *body) {
    body->action_work.parts.high = 0;
    body->action_count = 0;
}

static __inline__ void start_hover_idle(ActorRecord *body, SpriteFrameState *sprite,
                                        const ActorRecord *actor, u8 *idle_frames) {
    start_hover_frames(sprite, actor, idle_frames);
    reset_bob(body);
}

static __inline__ void resume_hover(ActorRecord *body, ActorRecord *actor) {
    actor->creature.state_flags |= ACTOR_HOVERING;
    body->action_state_flags &= ~ACTION_NO_GRAVITY;
}

/* Show the carried frames and clear the height offset. */
static __inline__ void set_carried_pose(ActorRecord *body, SpriteFrameState *sprite,
                                        const ActorRecord *actor, u8 *frames) {
    SELECT_VIEW_FRAMES(sprite, frames, actor->creature.facing);
    body->height_offset.value = 0;
}

static __inline__ void stop_bob_when_lifted(ActorRecord *body) {
    /* Keep the displayed height when the bob stops. */
    body->height_offset.parts.high -= body->action_work.parts.high;
    reset_bob(body);
}

/* Raise one level when the actor is due and its turn has come. A nonzero result means
 * that the monster now also qualifies for replacement. */
static __inline__ s32 level_up_and_check_replacement(ActorRecord *body, ObjectPosition *position,
                                                     SpriteFrameState *sprite, ActorRecord *actor) {
    s32 eligible = can_entity_gain_level(actor);

    if (eligible) {
        eligible = apply_pending_actor_level_up(body, position, sprite, actor);
    }
    return eligible;
}

/* Update the room even between turns: the idle look, the Holy Beam test and the route read it. */
static __inline__ s32 update_room_and_check_turn(SpriteFrameState *sprite,
                                                 const ActorRecord *actor) {
    sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    return actor->creature.pending_turn_updates > 0;
}

/* off_player_tile in path_choice.h is the opposite test. It reads the player's tile first. */
static __inline__ s32 on_player_tile(const SpriteFrameState *sprite) {
    return sprite->tile_x == reference_tile_object.tile_x &&
           sprite->tile_y == reference_tile_object.tile_y;
}

/* During selection, a deferred actor gets another visit just before the player. */
static __inline__ s32 defer_turn_choice(ActorRecord *actor) {
    s32 defer = g_dungeon_status.flags & TURN_ACTORS_CHOOSE;

    if (defer) {
        defer = try_defer_path_choice(actor);
    }
    return defer;
}

/* A nonzero result is final, including a blocked attack. */
static __inline__ void handle_attack(ActorRecord *body, ObjectPosition *position,
                                     SpriteFrameState *sprite, ActorRecord *actor) {
    if (try_monster_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
        begin_monster_attack(body, position, sprite, actor);
    }
}

/* Unlike face_player in path_choice.h, this does not remember which way the angle was rounded. */
static __inline__ void look_at_player(ActorRecord *actor, const SpriteFrameState *sprite) {
    /* The callee changes one flag of this word. It has no start value and is not used here. */
    u16 facing_flags;

    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        sprite->tile_x, sprite->tile_y,
        reference_tile_object.tile_x, reference_tile_object.tile_y,
        &facing_flags);
}

/* Face the player even if there is no attack to join. The result is the player's action. */
static __inline__ u8 look_at_player_and_get_action(ActorRecord *actor,
                                                   const SpriteFrameState *sprite) {
    look_at_player(actor, sprite);
    return primary_actor_record->action_id;
}

static __inline__ void look_at_nearby_player_when_idle(ActorRecord *actor,
                                                       const SpriteFrameState *sprite) {
    /* Diagonal neighbors must also share a room index. */
    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
        (sprite->room_index < 0 || !has_holy_beam(sprite->room_index)) &&
        !(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) &&
        beside_player(sprite) != 0) {
        look_at_player(actor, sprite);
    }
}

/* Leave the animation alone during selection or after a sprite update. */
static __inline__ s32 keep_current_frames(const SpriteFrameState *sprite) {
    s32 skip = g_dungeon_status.flags & TURN_ACTORS_CHOOSE;

    if (!skip) {
        skip = sprite->flags & SPRITE_UPDATED_THIS_FRAME;
    }
    return skip;
}

#endif
