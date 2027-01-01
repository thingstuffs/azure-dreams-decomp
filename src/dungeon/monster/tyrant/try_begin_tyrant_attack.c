#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/tyrant/try_begin_tyrant_attack.h"
#include "dungeon/effect/screen.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Starts Tyrant's attack on the faced neighbor (any one when wild) if height allows. Returns 1 if started, 0 without
 * a target, -1 if it has to wait. */
s16 try_tyrant_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    ActorRecord *target;
    u16 status_flags;
    u16 is_wild;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    target = probe_directional_neighbor(actor, sprite->tile_x,
                                        sprite->tile_y, actor->creature.facing);

    if ((body->action_state_flags & TYRANT_WILD)
            ? target == NULL
            : check_entity_interaction_compatibility(actor, target) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
        if (status_flags & TURN_PLAYER_STEP) {
            return MONSTER_ATTACK_DEFERRED;
        }
    }

    if ((u16)(-get_actor_height_difference(target, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }
    body->action_id = ACTOR_STATE_ATTACK;
    body->action_phase = ACTOR_LONG_ATTACK_WIND_UP;
    body->action_callback.handler = NULL;
    actor->creature.accuracy = ACCURACY_NORMAL;
    actor->creature.attack_bonus = 0;
    is_wild = body->action_state_flags & TYRANT_WILD;
    /* BYTES: the original tests this value but the branch left no code; the assignment inside is a stand-in that nothing reads. */
    if (is_wild) {
        target = NULL;
    }
    (sprite->frameTable) = tyrant_direction_frames;
    select_sprite_entry(sprite,
                        tyrant_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                        0);
    actor->creature.pending_turn_updates--;
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    return MONSTER_ATTACK_STARTED;
}
