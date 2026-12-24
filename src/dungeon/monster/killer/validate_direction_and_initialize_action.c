#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/item/actor_target.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"

#include "dungeon/monster/killer.h"
#include "dungeon/effect.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/direction.h"

/* Validates the actor's direction and state, then initializes its action and animation. */
s16 validate_direction_and_initialize_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *flags_base;
    u8 *direction_frames;
    u16 flags;
    ActorRecord *neighbor;
    s16 relative_height;
    s32 result;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    flags_base = &g_dungeon_status;
    result = 0;
    if (flags_base->flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return result;
    }

    flags = flags_base->flags;
    if (flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if ((actor->action_flags & ACTOR_ACTION_PENDING) == 0 && (flags & TURN_PLAYER_STEP) != 0) {
        return -1;
    }

    relative_height = -get_actor_height_difference(neighbor, actor);
    if (relative_height < -ATTACK_HEIGHT_REACH || relative_height > ATTACK_HEIGHT_REACH) {
        return result;
    }
    result = 1;
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    body->action_phase = 0;
    body->action_callback.handler = 0;
    if (body->action_state_flags & KILLER_GET_SERIOUS_CHOSEN) {
        body->action_id = KILLER_STATE_GET_SERIOUS;
        if (actor->flags1C & ACTOR_ANGRY) {
            body->action_state_flags |= KILLER_WAS_ANGRY;
        } else {
            body->action_state_flags &= ~KILLER_WAS_ANGRY;
        }
        body->tail.scratch.killer.saved_luck = actor->luck;
        actor->luck = 0xFF;
        actor->accuracy = 0x7E;
        actor->attack_bonus = 8;
    } else {
        body->action_id = ACTOR_STATE_ATTACK;
        actor->accuracy = ACCURACY_NORMAL;
        actor->attack_bonus = 8;
    }

    direction_frames = killer_direction_frames;
    sprite->frameTable = direction_frames;
    select_sprite_entry(sprite, direction_frames[VIEW_DIRECTION(actor->facing)], 0);
    actor->pending_turn_updates--;
    prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
    if ((body->action_state_flags & KILLER_GET_SERIOUS_CHOSEN) == 0) {
        actor->flags1C &= ~ACTOR_CRITICAL_HIT;
    }
    return result;
}
