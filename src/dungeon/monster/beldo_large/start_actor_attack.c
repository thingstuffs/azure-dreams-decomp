#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* End the path choice and, with the action slot, start Beldo's attack on the faced tile. Full accuracy and a bonus of
 * 32 are set only after the hit has been worked out. */
void begin_beldo_large_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_callback.handler = NULL;
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = 0;
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_FULL;
            actor->creature.attack_bonus = 0x20;
        }
    }
}
