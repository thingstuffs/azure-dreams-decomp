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

/* With the action slot, spend a turn starting hypnosis if selected. Otherwise start a normal attack and prepare its
 * hit. */
void begin_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) || try_claim_dungeon_action_slot(actor) != 0) {
        return;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_callback.handler = NULL;
        body->action_phase = 0;

        if (body->action_state_flags & DREAMIN_HYPNOSIS_CHOSEN) {
            body->action_id = DREAMIN_STATE_HYPNOSIS;
            actor->creature.accuracy = 0x10;
            actor->creature.attack_bonus = 0x10;
        } else {
            body->action_id = ACTOR_STATE_ATTACK;
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
        SELECT_VIEW_FRAMES(sprite, dreamin_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;

        if (body->action_id == ACTOR_STATE_ATTACK) {
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        }
    }
}
