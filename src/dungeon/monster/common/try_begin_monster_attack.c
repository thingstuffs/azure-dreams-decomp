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
#include "dungeon/monster/path_choice.h"

/* Start the monster's attack the way it faces if it gets the action slot: uses a pending turn, with normal accuracy and no
 * attack bonus. */
void begin_monster_attack_at_normal_accuracy(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                             ActorRecord *actor) {
    close_path_choice(actor);
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = ACTOR_QUICK_ATTACK_WIND_UP;
            SELECT_VIEW_FRAMES(sprite, nyuel_attack_direction_frames, actor->creature.facing);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        }
    }
}
