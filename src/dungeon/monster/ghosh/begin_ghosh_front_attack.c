#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player/object.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Starts Ghosh's front attack against a compatible neighbour within 64 height
 * units; returns 1 when started, 0 if no target suits, -1 while busy. */
s16 begin_ghosh_front_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local, as in its Beldo twin */
    ActorRecord *target;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);

    if (check_entity_interaction_compatibility(actor, target) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }

    if ((u16)(-get_actor_height_difference(target, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return MONSTER_ATTACK_REJECTED;
    }

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);

    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = ACTOR_STAGED_ATTACK_WIND_UP;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 6;
        actor->creature.pending_turn_updates--;

        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }

    return MONSTER_ATTACK_DEFERRED;
}
