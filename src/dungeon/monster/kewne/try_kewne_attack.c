#include "dungeon/monster/kewne.h"
#include "dungeon/monster/kewne_frames.h"
#include "dungeon/player/object.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"


#include "shared/dungeon_floor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"

/* Select and start an actor action based on the target delta. */
/* Chooses one of three Kewne attacks by target height; returns its mode, 0 for no valid target, or -1
 * while busy. */
s16 try_kewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *visual_data, ActorRecord *actor) {
    u8 *frame_table;
    u8 *phase_page;
    u8 new_action;
    s32 selected_mode;
    ActorRecord *target;
    u16 target_delta;
    s16 action_mode;
    u16 pending_amount;
    u8 status;
    u16 stored_amount;

    status = actor->movement_queue_state;

    actor->movement_queue_state = status & 0x7F;
    action_mode = 0;
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }

    target = probe_directional_neighbor(actor, visual_data->tile_x, visual_data->tile_y,
        actor->facing);
    if (check_entity_interaction_compatibility(actor, target) == 0) {
        return 0;
    }
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & 8)) {
        return -1;
    }

    target_delta = -get_actor_height_difference(target, actor);
    if ((u16)(target_delta - 0x20) < 0x21U) {
        action_mode = 1;
    } else if ((u16)(target_delta + 0x10) < 0x31U) {
        action_mode = 2;
    } else if ((u16)(target_delta + 0x40) >= 0x31U) {
        return action_mode;
    } else {
        action_mode = 3;
    }

    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, 8, 0x300);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    selected_mode = action_mode;
    body->action_phase = 0;
    if (selected_mode == 1) {
        body->action_callback.handler = 0;
        visual_data->frameTable = kewne_trail_attack_start_direction_frames;
        new_action = ACTOR_STATE_ATTACK;
        body->action_state_flags |= 8;
        body->action_id = new_action;
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
    } else if (selected_mode == 2) {
        body->action_callback.handler = 0;
        visual_data->frameTable = kewne_frame_set_3;
        new_action = KEWNE_STATE_ELLIPSE_ATTACK;
        body->action_state_flags |= 8;
        body->action_id = new_action;
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
    } else {
        body->action_callback.handler = 0;
        visual_data->frameTable = kewne_frame_set;
        body->action_id = KEWNE_STATE_LEAP_ATTACK;
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
        actor->flags1C &= ~ACTOR_HOVERING;
    }

    /* BYTES: Loading the named angle changes the frame selection code. */
    phase_page = (u8 *)0x80080000;
    frame_table = visual_data->frameTable;

    select_sprite_entry(visual_data,
        frame_table[((*(s16 *)(phase_page + 0x3228) + actor->facing + 0x100)
        >> 9) & 7], 0);
    actor->pending_turn_updates--;
    prepare_directional_attack(actor, visual_data, actor->facing, 1, 0);
    stored_amount = body->height_offset.parts.high;
    pending_amount = body->action_work.parts.high;
    body->action_work.parts.high = 0;
    body->action_count = 0;
    body->height_offset.parts.high = stored_amount - pending_amount;
    return action_mode;
}
