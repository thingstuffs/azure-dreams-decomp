#include "dungeon/monster/baloon_frames.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"
#include "dungeon/monster/baloon.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

typedef struct Ent Ent;

/* Claims an action slot, takes one pending turn, stops Baloon hovering and starts its attack with the target and damage
 * prepared.
 */
void begin_baloon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_callback.handler = NULL;
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = 0;
            actor->creature.pending_turn_updates--;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            SELECT_VIEW_FRAMES(sprite, baloon_attack_frames, actor->creature.facing);
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}
