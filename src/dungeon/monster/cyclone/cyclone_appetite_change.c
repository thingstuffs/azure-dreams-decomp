/* Start Cyclone's appetite spell on a target or play the gesture for a blocked path or a miss. */
#include "dungeon/level/tile_flags.h"
#include "shared/entity.h"
#include "dungeon/monster/cyclone/cyclone_appetite_change.h"
#include "dungeon/monster/cyclone.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/object/action_state.h"

#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"

/* Faces Cyclone's target and starts the appetite change if it can claim the action slot, outside turn choice and the
 * player's step. */
void face_target_and_begin_cyclone_appetite_change(ActorRecord *body, ObjectPosition *position,
                                                   SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_flags;
    ObjectNodeHeader *actor_base;
    SpriteFrameState *target_sprite;
    u8 *direction_frames;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP))) {
        if (try_claim_dungeon_action_slot(actor) == 0) {
            actor_base = NODE_HEADER(actor);
            apply_camera_offset_and_select_target(actor_base, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            if (try_claim_dungeon_action_slot(actor) == 0) {
                target_sprite = NODE_HEADER(actor->creature.target)->sprite;
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x,
                    sprite->tile_y,
                    target_sprite->tile_x,
                    target_sprite->tile_y,
                    &facing_flags);
                direction_frames = cyclone_appetite_direction_frames;
                body->action_id = CYCLONE_STATE_CHANGE_APPETITE;
                body->action_phase = CYCLONE_EFFECT_CREATE;
                body->action_callback.handler = NULL;
                SELECT_VIEW_FRAMES(sprite, direction_frames, actor->creature.facing);
                advance_status_timers(actor);
                actor->creature.pending_turn_updates--;
                body->action_state_flags |= ACTION_NO_GRAVITY;
                start_camera_tracking_if_near(actor_base, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            }
        }
    }
}

/* Search up to four tiles ahead for Cyclone's appetite spell. Start it on a compatible target when allowed, or
 * report why it did not start. */
s16 try_begin_cyclone_appetite_change_ahead(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                            ActorRecord *actor) {
    s32 attempt;
    s32 tile_x;
    s32 tile_y;
    s32 direction;
    s32 next_x;
    s32 next_y;
    u16 call_direction;
    s16 floor_height;
    ActorRecord *target;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    attempt = 0;
    direction = FACING_DIRECTION(actor->creature.facing);
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    body->tail.scratch.cyclone.offset = 0;
    call_direction = direction;

    do {
        s32 try_x = (s16)tile_x;
        s32 try_y = (s16)tile_y;

        body->tail.scratch.cyclone.offset++;
        if (is_next_tile_blocked_or_without_floor(tile_origin(try_x), tile_origin(try_y), actor->creature.ground_height,
                                                  call_direction << DIRECTION_SHIFT) != 0) {
            body->tail.scratch.cyclone.offset--;
            return 2;
        }

        floor_height = sample_terrain_surface_height(
            tile_center(try_x + dir_step_x[direction]),
            tile_center(try_y + dir_step_y[direction]), actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height > TERRAIN_NO_FLOOR) {
            body->tail.scratch.cyclone.offset--;
            return 3;
        }
        if ((u16)(floor_height - actor->creature.ground_height + 63) >= 127) {
            body->tail.scratch.cyclone.offset--;
            return 3;
        }

        next_x = tile_x + (u16)dir_step_x[direction];
        next_y = tile_y + (u16)dir_step_y[direction];
        target = find_eligible_entry_at_coordinates(actor, (u16)next_x, (u16)next_y);
        actor->creature.target = target;
        if (target != NULL) {
            break;
        }

        attempt++;
        tile_x += (u16)dir_step_x[direction];
        tile_y += (u16)dir_step_y[direction];
    } while (attempt < 4);

    if (attempt >= 4) {
        return 3;
    }
    if (check_entity_interaction_compatibility(actor, target) == 0) {
        return 0;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    body->action_phase = CYCLONE_EFFECT_CREATE;
    body->action_callback.handler = NULL;
    body->action_id = CYCLONE_STATE_CHANGE_APPETITE;
    SELECT_VIEW_FRAMES(sprite, cyclone_appetite_direction_frames, actor->creature.facing);
    advance_status_timers(actor);
    actor->creature.pending_turn_updates--;
    return 1;
}

/* Claim the action slot and spend a turn starting the appetite gesture. A party member cures anorexia, while other
 * Cyclones try to inflict it. */
void begin_cyclone_appetite_change(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        ObjectNodeHeader *actor_base = NODE_HEADER(actor);
        apply_camera_offset_and_select_target(actor_base, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = CYCLONE_STATE_CHANGE_APPETITE;
            body->action_callback.handler = NULL;
            body->action_phase = CYCLONE_EFFECT_CREATE;
            SELECT_VIEW_FRAMES(sprite, cyclone_appetite_direction_frames, actor->creature.facing);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }
    }
}

/* When Cyclone gets the action slot, start the blocked appetite gesture for a path cut short by a blocked tile or
 * missing floor. */
void begin_cyclone_appetite_change_blocked(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = CYCLONE_STATE_APPETITE_BLOCKED;
            body->action_callback.handler = NULL;
            body->action_phase = CYCLONE_EFFECT_CREATE;
            SELECT_VIEW_FRAMES(sprite, cyclone_appetite_direction_frames, actor->creature.facing);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }
    }
}

/* Start Cyclone's appetite gesture for the case that misses (a floor step or no target in reach), once it gets the
 * action slot. */
void begin_cyclone_appetite_change_missed(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = CYCLONE_STATE_APPETITE_MISSED;
            body->action_callback.handler = NULL;
            body->action_phase = CYCLONE_EFFECT_CREATE;
            SELECT_VIEW_FRAMES(sprite, cyclone_appetite_direction_frames, actor->creature.facing);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }
    }
}
