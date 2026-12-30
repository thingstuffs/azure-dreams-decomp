#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/item/actor_target.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"

#include "dungeon/monster/killer.h"
#include "dungeon/effect.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/direction.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Starts Killer's attack or chosen Get Serious on the faced neighbor. Returns 1 if started, 0 without a fit target,
 * -1 if it has to wait. */
s16 try_killer_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    u8 *direction_frames;
    u16 turn_flags;
    ActorRecord *neighbor;
    s16 relative_height;
    s32 attack_result;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    dungeon_status = &g_dungeon_status;
    attack_result = MONSTER_ATTACK_REJECTED;
    if (dungeon_status->flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return attack_result;
    }

    turn_flags = dungeon_status->flags;
    if (turn_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((actor->creature.action_flags & ACTOR_ACTION_PENDING) == 0 && (turn_flags & TURN_PLAYER_STEP) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    relative_height = -get_actor_height_difference(neighbor, actor);
    if (relative_height < -ATTACK_HEIGHT_REACH || relative_height > ATTACK_HEIGHT_REACH) {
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
    if (body->action_state_flags & KILLER_GET_SERIOUS_CHOSEN) {
        body->action_id = KILLER_STATE_GET_SERIOUS;
        if (actor->creature.state_flags & ACTOR_ANGRY) {
            body->action_state_flags |= KILLER_WAS_ANGRY;
        } else {
            body->action_state_flags &= ~KILLER_WAS_ANGRY;
        }
        body->tail.scratch.killer.saved_luck = actor->creature.luck;
        actor->creature.luck = ACTOR_STAT_MAX;
        actor->creature.accuracy = 0x7E;
        actor->creature.attack_bonus = 8;
    } else {
        body->action_id = ACTOR_STATE_ATTACK;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 8;
    }

    direction_frames = killer_direction_frames;
    sprite->frameTable = direction_frames;
    select_sprite_entry(sprite, direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
    actor->creature.pending_turn_updates--;
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    if ((body->action_state_flags & KILLER_GET_SERIOUS_CHOSEN) == 0) {
        actor->creature.state_flags &= ~ACTOR_CRITICAL_HIT;
    }
    return attack_result;
}
