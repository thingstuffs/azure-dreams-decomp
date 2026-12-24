#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/ghosh.h"
#include "shared/entity.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/camera_follow.h"

typedef struct Ent Ent;



/* Clear the actor flag and update its action state when both checks pass. */
void begin_ghosh_directional_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_callback.handler = 0;
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = 0;
            actor->pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            actor->accuracy = ACCURACY_NORMAL;
            actor->attack_bonus = 6;
        }
    }
}
