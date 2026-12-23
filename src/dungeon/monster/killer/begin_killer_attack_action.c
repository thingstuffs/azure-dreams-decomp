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

/* Updates the actor's action state and directional animation when it can act. */
void begin_killer_attack_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)
        && (apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH), try_claim_dungeon_action_slot(actor) == 0)) {
        body->action_callback.handler = 0;
        body->action_phase = 0;
        if (body->action_state_flags & 0x8000) {
            body->action_id = KILLER_STATE_GET_SERIOUS;
            if (actor->flags1C & ACTOR_ANGRY) {
                body->action_state_flags |= 0x4000;
            } else {
                body->action_state_flags &= 0xBFFF;
            }
            body->tail.scratch.killer.saved_luck = actor->luck;
            actor->luck = 0xFF;
            actor->accuracy = 0x7E;
            actor->attack_bonus = 8;
        } else {
            body->action_id = ACTOR_STATE_ATTACK;
            actor->accuracy = 0x7C;
            actor->attack_bonus = 8;
        }
        sprite->frameTable = killer_direction_frames;
        select_sprite_entry(sprite, killer_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        if (!(body->action_state_flags & 0x8000)) {
            actor->flags1C &= ~ACTOR_CRITICAL_HIT;
        }
    }
}

