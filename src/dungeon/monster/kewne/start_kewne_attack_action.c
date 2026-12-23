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

/* Clears the actor flag and conditionally updates its state and directional animation. */
void start_kewne_attack_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = KEWNE_STATE_ELLIPSE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            sprite->frameTable = kewne_frame_set_3;
            select_sprite_entry(sprite, kewne_frame_set_3[VIEW_DIRECTION(actor->facing)], 0);
            actor->pending_turn_updates--;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
        }
    }
}
