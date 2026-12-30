#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/item/actor_target.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/dragon/transition_effect.h"

/*
 * Checks a compatible neighbor within 64 height units, then starts U-Boat's attack. A submerged
 * U-Boat surfaces first.
 */
s16 try_u_boat_attack_or_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    ActorRecord *nearby_actor;
    s16 relative_height;
    u16 path_length_or_result;
    DungeonGlobalStatus *status;

    path_length_or_result = actor->creature.movement_queue_state & PATH_LENGTH_MASK;
    actor->creature.movement_queue_state = path_length_or_result;
    status = &g_dungeon_status;
    path_length_or_result = MONSTER_ATTACK_REJECTED;
    if (status->flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    nearby_actor = probe_directional_neighbor(actor, sprite->tile_x,
                                              sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, nearby_actor) == 0) {
        return path_length_or_result;
    }

    if (status->flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (status->flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    relative_height = -get_actor_height_difference(nearby_actor, actor);
    if (relative_height >= -ATTACK_HEIGHT_REACH && relative_height <= ATTACK_HEIGHT_REACH) {
        path_length_or_result = MONSTER_ATTACK_STARTED;
        if (try_claim_dungeon_action_slot(actor) != 0) {
            return MONSTER_ATTACK_DEFERRED;
        }
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) != 0) {
            return MONSTER_ATTACK_DEFERRED;
        }

        body->action_phase = 0;
        if (body->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.pending_turn_updates--;
        } else {
            begin_u_boat_surface(body, position, sprite, 1, U_BOAT_SURFACE_FOR_ORDER);
        }
    }
    return path_length_or_result;
}
