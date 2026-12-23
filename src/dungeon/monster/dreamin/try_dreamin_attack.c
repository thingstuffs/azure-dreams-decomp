#include "dungeon/player/object.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/monster/dreamin.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Attempt an actor transition and update its state and sprite on success. */
s16 try_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 status_flags;
    DungeonGlobalStatus *status;
    s32 transitioned;
    ActorRecord *target;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    status = &g_dungeon_status;
    transitioned = 0;
    if (status->flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    target = probe_directional_neighbor(actor, sprite->tile_x,
                           sprite->tile_y, actor->facing);
    if (check_entity_interaction_compatibility(actor, target) == 0) {
        return transitioned;
    }
    status_flags = status->flags;

    if (status_flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (status_flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if ((s16)(-get_actor_height_difference(target, actor) + 0x40) >= 0x81U) {
        return transitioned;
    }

    transitioned = 1;
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    body->action_phase = 0;
    body->action_callback.handler = 0;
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
    if (body->action_id != ACTOR_STATE_ATTACK) {
        return transitioned;
    }
    prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
    return transitioned;

}
