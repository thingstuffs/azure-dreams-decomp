#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/item/actor_target.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Starts Beldo's attack against a compatible neighbor within 64 height units; returns 1, 0 if unsuitable,
 * or -1 if busy. */
s16 try_beldo_large_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    ActorRecord *nearby_actor;
    s16 relative_height;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    nearby_actor = probe_directional_neighbor(
        actor,
        sprite->tile_x,
        sprite->tile_y,
        actor->creature.facing);

    if (check_entity_interaction_compatibility(actor, nearby_actor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) &&
        (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }

    relative_height = -get_actor_height_difference(nearby_actor, actor);
    if (relative_height < -ATTACK_HEIGHT_REACH || relative_height > ATTACK_HEIGHT_REACH) {
        return MONSTER_ATTACK_REJECTED;
    }

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);

    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = 0;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_FULL;
        actor->creature.attack_bonus = 32;
        actor->creature.pending_turn_updates--;

        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }

    return MONSTER_ATTACK_DEFERRED;
}
