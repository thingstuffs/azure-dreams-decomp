#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/nyuel.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"


typedef struct Ent Ent;
#include "dungeon/data.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Update action state and start a directional animation if the actor passes the checks. */
void start_directional_animation_if_allowed(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            sprite->frameTable = nyuel_frame_set_8;
            select_sprite_entry(sprite, nyuel_frame_set_8[VIEW_DIRECTION(actor->facing)], 0);
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
            actor->pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        }
    }
}
