#include "dungeon/monster/kewne.h"
#include "dungeon/monster/kewne_frames.h"
#include "dungeon/player/object.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"

#include "shared/dungeon_floor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Chooses one of three Kewne attacks by target height; returns its mode, 0 for no valid target, or -1
 * while busy. */

static __inline__ void set_kewne_attack(ActorRecord *body, SpriteFrameState *sprite, ActorRecord *actor,
                                        u8 *frames, u8 action) {
    body->action_callback.handler = NULL;
    sprite->frameTable = frames;
    if (action != KEWNE_STATE_LUNGE_ATTACK) {
        body->action_state_flags |= ACTION_NO_GRAVITY;
    }
    body->action_id = action;
    actor->creature.accuracy = ACCURACY_NORMAL;
    actor->creature.attack_bonus = 0;
}

/* The target height selects the attack before Kewne claims the action slot. */
s16 try_kewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *frame_table;
    ActorRecord *target;
    s16 target_delta;
    s16 action_mode;
    u16 bob_offset;
    u8 queue_state;
    u16 height_offset;

    queue_state = actor->creature.movement_queue_state;

    actor->creature.movement_queue_state = queue_state & PATH_LENGTH_MASK;
    action_mode = KEWNE_ATTACK_NONE;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return KEWNE_ATTACK_BUSY;
    }

    target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                        actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, target) == 0) {
        return KEWNE_ATTACK_NONE;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return KEWNE_ATTACK_BUSY;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return KEWNE_ATTACK_BUSY;
    }

    target_delta = -get_actor_height_difference(target, actor);
    if (target_delta >= 0x20 && target_delta <= ATTACK_HEIGHT_REACH) {
        action_mode = KEWNE_ATTACK_TRAIL;
    } else if (target_delta >= -0x10 && target_delta <= 0x20) {
        action_mode = KEWNE_ATTACK_ELLIPSE;
    } else if (target_delta < -ATTACK_HEIGHT_REACH || target_delta > -0x10) {
        return action_mode;
    } else {
        action_mode = KEWNE_ATTACK_LUNGE;
    }

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return KEWNE_ATTACK_BUSY;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return KEWNE_ATTACK_BUSY;
    }

    body->action_phase = 0;
    if (action_mode == KEWNE_ATTACK_TRAIL) {
        set_kewne_attack(body, sprite, actor, kewne_trail_attack_start_direction_frames, ACTOR_STATE_ATTACK);
    } else if (action_mode == KEWNE_ATTACK_ELLIPSE) {
        set_kewne_attack(body, sprite, actor, kewne_ellipse_attack_start_direction_frames, KEWNE_STATE_ELLIPSE_ATTACK);
    } else {
        set_kewne_attack(body, sprite, actor, kewne_frame_set, KEWNE_STATE_LUNGE_ATTACK);
        actor->creature.state_flags &= ~ACTOR_HOVERING;
    }

    frame_table = sprite->frameTable;
    select_sprite_entry(sprite, frame_table[VIEW_DIRECTION(actor->creature.facing)], 0);
    actor->creature.pending_turn_updates--;
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    height_offset = body->height_offset.w.i;
    bob_offset = body->action_work.parts.high;
    body->action_work.parts.high = 0;
    body->action_count = 0;
    body->height_offset.w.i = height_offset - bob_offset;
    return action_mode;
}
