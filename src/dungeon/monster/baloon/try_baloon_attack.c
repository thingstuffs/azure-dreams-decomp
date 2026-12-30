#include "dungeon/player/object.h"
#include "dungeon/monster/baloon_frames.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/data.h"

typedef struct Ent Ent;

#include "dungeon/item/get_actor_height_difference_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Tries to start Baloon's attack: returns 1 if it starts, 0 if the neighbor cannot be attacked from here and -1 to
 * try later. */
s16 try_baloon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 attack_result;
    s32 action_ready;
    ActorRecord *neighbor;
    s32 turn_flags;
    u8 *anim_table;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    action_ready = MONSTER_ATTACK_REJECTED;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                                          sprite->tile_y,
                                          actor->creature.facing);
    attack_result = 0;
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }

    attack_result = MONSTER_ATTACK_DEFERRED;
    turn_flags = g_dungeon_status.flags;
    if (turn_flags & TURN_ACTORS_CHOOSE) {
        return attack_result;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
        if (turn_flags & TURN_PLAYER_STEP) {
            return attack_result;
        }
    }

    if ((u16)((0 - get_actor_height_difference(neighbor, actor)) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return action_ready;
    }

    action_ready = MONSTER_ATTACK_STARTED;
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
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

    attack_result = action_ready;
    body->action_phase = 0;
    if (attack_result != MONSTER_ATTACK_REJECTED) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        anim_table = baloon_attack_frames;
        SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    }
    return attack_result;
}
