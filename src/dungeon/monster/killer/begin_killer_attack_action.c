#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"

typedef struct Ent Ent;
#include "dungeon/monster/killer.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Starts Killer's attack when it can act: a normal attack, or Get Serious, which saves Killer's luck and raises it to
 * 255. */
void begin_killer_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) || try_claim_dungeon_action_slot(actor) != 0) {
        return;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_callback.handler = NULL;
        body->action_phase = 0;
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
        SELECT_VIEW_FRAMES(sprite, killer_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        if (!(body->action_state_flags & KILLER_GET_SERIOUS_CHOSEN)) {
            actor->creature.state_flags &= ~ACTOR_CRITICAL_HIT;
        }
    }
}
