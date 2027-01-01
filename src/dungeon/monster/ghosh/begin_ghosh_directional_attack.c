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

/* Start Ghosh's attack the way it faces if it gets the action slot, which uses a pending turn. Normal accuracy and a
 * bonus of 6 are set only after the hit has been worked out. */
void begin_ghosh_directional_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_callback.handler = NULL;
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = ACTOR_STAGED_ATTACK_WIND_UP;
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 6;
        }
    }
}
