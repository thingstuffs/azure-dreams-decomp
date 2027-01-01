#include "common.h"
#include "dungeon/monster/kewne_frames.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/camera_follow.h"

typedef struct Ent Ent;

/* Ends the path choice and, with the action slot, starts Kewne's ellipse attack on the faced tile, with gravity off.
 * Normal accuracy is set only after the hit has been worked out. */
void begin_kewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = KEWNE_STATE_ELLIPSE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = KEWNE_ELLIPSE_ATTACK_BEGIN;
            SELECT_VIEW_FRAMES(sprite, kewne_ellipse_attack_start_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}
