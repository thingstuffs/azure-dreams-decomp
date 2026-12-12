#include "engine/graphics/select_sprite_entry_api.h"
/* Pulunpa target scanning and nearby directional action selection. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "records/Rec_func_800A9E70_arg0.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/item.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/pulunpa_direction_frames.h"


/*
 * Converts the direction index to an angle by shifting it left nine bits, returning the signed low
 * halfword.
 */
static __inline__ s16 scan_angle(s32 direction)
{
    return direction << 9;
}

/* Selects a neighboring target and starts an action when the reference entity is nearby. */
s32 select_nearby_target_and_start_action(ActorRecord *action_state, ObjectPosition *unused, SpriteFrameState *actor_pos_arg, ActorRecord *actor) {
    u16 distance;
    s32 neighbor_flags;
    s32 direction;
    u16 reference_found;
    s32 result;
    ActorRecord *neighbor;
    SpriteFrameState *target_pos;
    ActorRecord *target;

    target = NULL;
    actor->movement_queue_state = actor->movement_queue_state & 0x7F;
    reference_found = (s32) target;
    if ((g_dungeon_status.flags & 0x2008) || ((has_pending_actor_or_turn_action(actor) << 0x10) != 0)) {
        result = -1;
        return result;
    }
    for (direction = 0; direction < 8; direction++) {
    neighbor = probe_directional_neighbor(actor, actor_pos_arg->tile_x, actor_pos_arg->tile_y,
        scan_angle(direction));
    if (neighbor != NULL) {
        if (neighbor == ((u8 *)dungeon_actor_ring_anchor)) {
            reference_found = 1;
        } else {
            neighbor_flags = neighbor->flags14;
            if (neighbor_flags & 0x4000) {
                if (!(neighbor_flags & 0x20000000)) {
                    target = neighbor;
                }
            }
        }
    }
    }
    if ((target != NULL) && (reference_found & 0xFFFF)) {
        reference_found = (s16) (g_dungeon_status.activity_counts.parts.pending_action_count + 1);
        g_dungeon_status.activity_counts.parts.pending_action_count = reference_found;
        actor->target = target;
        update_actor_status_and_mp(target);
        action_state->action_id = 0x17;
        action_state->action_phase = 0;
        action_state->unk_8C.word = 0;
        target_pos = NODE_HEADER(actor->target)->sprite;
        actor->facing = get_rounded_facing_and_rounding_flag(actor_pos_arg->tile_x,
            actor_pos_arg->tile_y, target_pos->tile_x,
            target_pos->tile_y, &distance);
        actor_pos_arg->frameTable = pulunpa_target_facing_frames;
        select_sprite_entry(actor_pos_arg, pulunpa_target_facing_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
            >> 9) & 7], 0);
        display_actor_message(actor);
        result = 1;
        return result;
    }
    result = 0;
    return result;
}
