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


/*
 * Checks a compatible neighbor within 64 height units, then starts U-Boat's attack. A submerged
 * U-Boat surfaces first.
 */
s16 try_u_boat_attack_or_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *nearby_actor;
    s16 relative_height;
    u16 length_or_result;
    DungeonGlobalStatus *status;

    length_or_result = actor->creature.movement_queue_state & PATH_LENGTH_MASK;
    actor->creature.movement_queue_state = length_or_result;
    status = &g_dungeon_status;
    length_or_result = 0;
    if (status->flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    nearby_actor = probe_directional_neighbor(actor, sprite->tile_x,
        sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, nearby_actor) == 0) {
        return length_or_result;
    }

    if (status->flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (status->flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    relative_height = -get_actor_height_difference(nearby_actor, actor);
    if (relative_height >= -ATTACK_HEIGHT_REACH && relative_height <= ATTACK_HEIGHT_REACH) {
        length_or_result = 1;
        if (try_claim_dungeon_action_slot(actor) != 0) {
            return -1;
        }
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) != 0) {
            return -1;
        }

        body->action_phase = 0;
        if (body->tail.scratch.u_boat.submerged == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
            actor->creature.pending_turn_updates--;
        } else {
            begin_u_boat_surface(body, position, sprite, 1, 1);
        }
    }
    return length_or_result;
}
