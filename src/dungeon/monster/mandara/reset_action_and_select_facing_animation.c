#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
typedef struct Ent Ent;


#include "dungeon/monster/mandara.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Reset actor action state and select a facing-dependent animation when status checks pass. */
void reset_action_and_select_facing_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
        (try_claim_dungeon_action_slot(actor) == 0) &&
        (apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH),
         (try_claim_dungeon_action_slot(actor) == 0))) {
        body->action_callback.handler = 0;
        body->action_phase = 0;

        if (body->action_state_flags & MANDARA_SPIN_CHOSEN) {
            body->action_id = MANDARA_STATE_SPIN;
            actor->accuracy = 0x28;
            actor->attack_bonus = 0x10;
        } else {
            body->action_id = ACTOR_STATE_ATTACK;
            actor->accuracy = ACCURACY_NORMAL;
            actor->attack_bonus = 0;
        }

        SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, actor->facing);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
    }
}
