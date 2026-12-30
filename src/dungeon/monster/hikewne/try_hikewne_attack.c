#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/item/actor_target.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect.h"
#include "dungeon/monster/hikewne.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/dragon/transition_effect.h"

struct ActorRecord;

/* Starts Hikewne's attack against a compatible neighbor within 64 height units; returns 1, 0 if
 * unsuitable, or -1 if busy. */
s16 try_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 attack_started;
    s32 action_ready;
    ActorRecord *nearby_actor;
    u8 path_length;

    path_length = actor->creature.movement_queue_state;

    path_length &= PATH_LENGTH_MASK;
    actor->creature.movement_queue_state = path_length;
    action_ready = MONSTER_ATTACK_REJECTED;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    nearby_actor = probe_directional_neighbor(
        actor, sprite->tile_x, sprite->tile_y,
        actor->creature.facing);
    attack_started = 0;

    if (check_entity_interaction_compatibility(actor, nearby_actor) == 0) {
        return action_ready;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((actor->creature.action_flags & ACTOR_ACTION_PENDING) == 0) {
        if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
            return MONSTER_ATTACK_DEFERRED;
        }
    }

    if ((u16)(0 - get_actor_height_difference(nearby_actor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return action_ready;
    }

    action_ready = MONSTER_ATTACK_STARTED;
    if ((actor->creature.action_flags & ACTOR_ACTION_PENDING) == 0) {
        if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
            return MONSTER_ATTACK_DEFERRED;
        }
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }
    attack_started = action_ready;

    body->action_phase = 0;
    body->action_timer = 0;
    if (attack_started != MONSTER_ATTACK_REJECTED) {
        s32 facing;

        body->action_callback.handler = NULL;
        body->action_id = ACTOR_STATE_ATTACK;
        facing = actor->creature.facing;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, facing, ATTACK_ADJACENT_TILE, NULL);
    }

    return attack_started;
}
