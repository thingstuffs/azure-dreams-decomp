#include "dungeon/level/tile_flags.h"
#include "shared/entity.h"
/* Faces the target or searches ahead before starting the actor's action. */
#include "dungeon/monster/cyclone/face_target_and_start_action_g00250.h"
#include "dungeon/monster/cyclone.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/object/action_state.h"

#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"/* Face the target and initialize the actor action when status checks allow it. */
void face_target_and_start_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 distance;
    void *actor_base;
    SpriteFrameState *target;
    u8 *direction_frames;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP))) {
        if (try_claim_dungeon_action_slot(actor) == 0) {
            actor_base = NODE_HEADER(actor);
            apply_camera_offset_and_select_target(actor_base, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            if (try_claim_dungeon_action_slot(actor) == 0) {
                target = NODE_HEADER(actor->target)->sprite;
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x,
                    sprite->tile_y,
                    target->tile_x,
                    target->tile_y,
                    &distance);
                direction_frames = cyclone_frame_set_2;
                body->action_id = CYCLONE_STATE_CHANGE_APPETITE;
                body->action_phase = 0;
                body->action_callback.handler = 0;
                sprite->frameTable = direction_frames;
                select_sprite_entry(
                    sprite,
                    direction_frames[VIEW_DIRECTION(actor->facing)],
                    0);
                advance_status_timers(actor);
                actor->pending_turn_updates--;
                body->action_state_flags |= ACTION_NO_GRAVITY;
                select_nearby_target_and_initialize_slot(actor_base, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            }
        }
    }
}

/* Searches up to four tiles ahead for a target and starts the actor's action. */
s32 search_ahead_and_start_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 attempt;
    s32 tile_x;
    s32 tile_y;
    s32 direction;
    s32 step_offset;
    s32 next_x;
    s32 next_y;
    u16 call_direction;
    s16 *x_step;
    s16 *y_step;
    s16 floor_height;
    ActorRecord *target;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    attempt = 0;
    direction = FACING_DIRECTION(actor->facing);
    step_offset = direction << 1;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    x_step = dir_step_x + direction;
    body->tail.scratch.cyclone.offset = 0;
    call_direction = direction;

    do {
        s32 try_x = (s16)tile_x;
        s32 try_y = (s16)tile_y;
        s32 floor_x;
        s32 floor_y;

        body->tail.scratch.cyclone.offset++;
        if (check_layer_offset_height(tile_origin(try_x), tile_origin(try_y),
                           actor->ground_height, call_direction << 9) != 0) {
            body->tail.scratch.cyclone.offset--;
            return 2;
        }

        floor_y = dir_step_y;
        floor_x = (((try_x + *x_step) << 6) + TILE_SIZE / 2) & 0xFFE0;
        y_step = (s16 *)(step_offset + (u8 *)floor_y); /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
        floor_y = (((try_y + *y_step) << 6) + TILE_SIZE / 2) & 0xFFE0;
        floor_height = sample_terrain_surface_height(floor_x, floor_y,
                              actor->ground_height - HEIGHT_STEP);
        if (floor_height > TERRAIN_NO_FLOOR) {
            body->tail.scratch.cyclone.offset--;
            return 3;
        }
        if ((u16)(floor_height - actor->ground_height + 0x3F) >= 0x7F) {
            body->tail.scratch.cyclone.offset--;
            return 3;
        }

        next_x = tile_x + (u16)*x_step;
        next_y = tile_y + (u16)*y_step;
        target = find_eligible_entry_at_coordinates(actor, (u16)next_x, (u16)next_y);
        actor->target = target;
        if (target != 0) {
            break;
        }

        attempt++;
        tile_x += (u16)*x_step;
        tile_y += (u16)*y_step;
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
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    body->action_phase = 0;
    body->action_callback.handler = 0;
    body->action_id = CYCLONE_STATE_CHANGE_APPETITE;
    sprite->frameTable = cyclone_frame_set_2;
    select_sprite_entry(sprite,
                  cyclone_frame_set_2[VIEW_DIRECTION(actor->facing)],
                  0);
    advance_status_timers(actor);
    actor->pending_turn_updates--;
    return 1;
}

/* Update action state and select a direction-specific sprite when the actor is ready. */
void update_action_state_direction_specific(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *frame_table;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        void *actor_base = NODE_HEADER(actor);
        apply_camera_offset_and_select_target(actor_base, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = CYCLONE_STATE_CHANGE_APPETITE;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            frame_table = &dungeon_resource_buffer[D_801764A0_OFF];
            sprite->frameTable = frame_table;
            select_sprite_entry(sprite, frame_table[VIEW_DIRECTION(actor->facing)], 0);
            advance_status_timers(actor);
            actor->pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }
    }
}

/* Clear the actor flag and, when allowed, start a directional animation and update its action state. */
void clear_actor_action_flag_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = CYCLONE_STATE_APPETITE_BLOCKED;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            animation->frameTable = cyclone_frame_set_2;
            select_sprite_entry(animation, cyclone_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
            advance_status_timers(actor);
            actor->pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }
    }
}

/* Attempt an actor action and initialize its state and directional animation on success. */
void attempt_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = CYCLONE_STATE_APPETITE_MISSED;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            sprite->frameTable = cyclone_frame_set_2;
            select_sprite_entry(sprite, cyclone_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
            advance_status_timers(actor);
            actor->pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        }
    }
}
