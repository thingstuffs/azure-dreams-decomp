#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"

#include "dungeon/monster/dreamin.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Update actor action state and select its directional animation. */
void begin_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
        (try_claim_dungeon_action_slot(actor) == 0) &&
        (apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH),
         (try_claim_dungeon_action_slot(actor) == 0))) {
        body->action_callback.handler = 0;
        body->action_phase = 0;

        if (body->action_state_flags & 0x8000) {
            body->action_id = DREAMIN_STATE_HYPNOSIS;
            actor->accuracy = 0x10;
            actor->attack_bonus = 0x10;
        } else {
            body->action_id = ACTOR_STATE_ATTACK;
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
        }
        sprite->frameTable = dreamin_direction_frames;
        select_sprite_entry(sprite,
                      dreamin_direction_frames[VIEW_DIRECTION(actor->facing)],
                      0);
        actor->pending_turn_updates--;

        if (body->action_id == ACTOR_STATE_ATTACK) {
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        }
    }
}
