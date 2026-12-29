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
void begin_baloon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(entity) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(entity) == 0) {
            body->action_callback.handler = 0;
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = 0;
            entity->creature.pending_turn_updates--;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            entity->creature.state_flags &= ~ACTOR_HOVERING;
            SELECT_VIEW_FRAMES(sprite, baloon_attack_frames, entity->creature.facing);
            prepare_directional_attack(entity, sprite, entity->creature.facing, ATTACK_ADJACENT_TILE, 0);
            entity->creature.accuracy = ACCURACY_NORMAL;
            entity->creature.attack_bonus = 0;
        }
    }
}
