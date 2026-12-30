#include "dungeon/player/object.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/monster/dreamin.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Check the facing neighbor to start an attack or hypnosis. Hypnosis picks its target later. Return 1 on starting,
 * 0 for an unsuitable neighbor or -1 if busy. */
s16 try_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 status_flags;
    DungeonGlobalStatus *status;
    s32 attack_result;
    ActorRecord *target;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    status = &g_dungeon_status;
    attack_result = MONSTER_ATTACK_REJECTED;
    if (status->flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    target = probe_directional_neighbor(actor, sprite->tile_x,
                                        sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, target) == 0) {
        return attack_result;
    }
    status_flags = status->flags;

    if (status_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (status_flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((u16)(-get_actor_height_difference(target, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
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
    if (body->action_state_flags & DREAMIN_HYPNOSIS_CHOSEN) {
        body->action_id = DREAMIN_STATE_HYPNOSIS;
        actor->creature.accuracy = 0x10;
        actor->creature.attack_bonus = 0x10;
    } else {
        body->action_id = ACTOR_STATE_ATTACK;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
    }

    SELECT_VIEW_FRAMES(sprite, dreamin_direction_frames, actor->creature.facing);
    actor->creature.pending_turn_updates--;
    if (body->action_id != ACTOR_STATE_ATTACK) {
        return attack_result;
    }
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    return attack_result;
}
