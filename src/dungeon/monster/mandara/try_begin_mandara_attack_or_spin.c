#include "dungeon/player/object.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/monster/mandara.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/dragon/transition_effect.h"

/*
 * Starts Mandara's attack against a compatible neighbor within 64 height units and selects its
 * directional sprite; returns 1, 0 if unsuitable, or -1 if busy.
 */
s16 try_mandara_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 attack_result;
    ActorRecord *neighbor;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    attack_result = MONSTER_ATTACK_REJECTED;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                                          sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return attack_result;
    }

    attack_result = MONSTER_ATTACK_STARTED;
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    body->action_phase = 0;
    body->action_callback.handler = NULL;
    if (body->action_state_flags & MANDARA_SPIN_CHOSEN) {
        body->action_id = MANDARA_STATE_SPIN;
        actor->creature.accuracy = 0x28;
        actor->creature.attack_bonus = 0x10;
    } else {
        body->action_id = ACTOR_STATE_ATTACK;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
    }

    SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, actor->creature.facing);
    actor->creature.pending_turn_updates--;
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    return attack_result;
}
