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
s16 try_kewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *visual_data, ActorRecord *actor) {
    u8 *frame_table;
    u8 new_action;
    s32 selected_mode;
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

    target = probe_directional_neighbor(actor, visual_data->tile_x, visual_data->tile_y,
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

    selected_mode = action_mode;
    body->action_phase = 0;
    if (selected_mode == KEWNE_ATTACK_TRAIL) {
        body->action_callback.handler = 0;
        visual_data->frameTable = kewne_trail_attack_start_direction_frames;
        new_action = ACTOR_STATE_ATTACK;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        body->action_id = new_action;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
    } else if (selected_mode == KEWNE_ATTACK_ELLIPSE) {
        body->action_callback.handler = 0;
        visual_data->frameTable = kewne_ellipse_attack_start_direction_frames;
        new_action = KEWNE_STATE_ELLIPSE_ATTACK;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        body->action_id = new_action;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
    } else {
        body->action_callback.handler = 0;
        visual_data->frameTable = kewne_frame_set;
        body->action_id = KEWNE_STATE_LUNGE_ATTACK;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
    }

    frame_table = visual_data->frameTable;
    select_sprite_entry(visual_data, frame_table[VIEW_DIRECTION(actor->creature.facing)], 0);
    actor->creature.pending_turn_updates--;
    prepare_directional_attack(actor, visual_data, actor->creature.facing, ATTACK_ADJACENT_TILE, 0);
    height_offset = body->height_offset.parts.high;
    bob_offset = body->action_work.parts.high;
    body->action_work.parts.high = 0;
    body->action_count = 0;
    body->height_offset.parts.high = height_offset - bob_offset;
    return action_mode;
}
