#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/saber_frames.h"
#include "dungeon/actor.h"
#include "dungeon/monster/saber.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"


/* Updates movement toward a tile, its animation, and action completion. */
void update_tile_movement_and_action_completion(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *map_entity, ActorRecord *actor) {
    s32 state;
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 action_ticks;
    s32 actor_flags;
    u16 direction_aux;
    DungeonGlobalStatus *globals;

    state = action->action_phase;
    switch (state) {
    case 0:
        if (!(map_entity->flags & 0x6000)) {
            break;
        }
        map_entity->frameTable = saber_slot_f_hop_launch_frames;
        select_sprite_entry(
            map_entity,
            saber_slot_f_hop_launch_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        action->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->unk_9E = 5;
        action->unk_A4.value = 0;
        action->action_phase++;

    case 1:
        move_ticks = action->unk_9E;
        action->height_offset.value -= action->unk_A4.value;
        if (move_ticks != 0) {
            target_x = map_entity->tile_x;
            pos_x = motion->x.w.i;
            target_x <<= 6;
            pos_x -= 0x20;

            motion->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = motion->y.w.i;
            pos_y -= 0x20;
            motion->velocity_y.v =
                (((map_entity->tile_y << 6) - pos_y) << 16) /
                action->unk_9E;

            action->unk_A4.value =
                (-rsin(action->unk_9E * 0x199)) << 10;
        }

        height = action->height_offset.value;
        arc_offset = action->unk_A4.value;
        next_move_ticks = (u16)action->unk_9E;
        height += arc_offset;
        next_move_ticks -= 1;
        action->unk_9E = next_move_ticks;
        action->height_offset.value = height;
        if ((next_move_ticks << 16) < 0) {
            action->height_offset.value = 0;
            action->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            action->action_phase++;
        }

    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            action->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, map_entity->tile_x, map_entity->tile_y);
            map_entity->frameTable = saber_slot_f_hop_landing_frames;
            select_sprite_entry(
                map_entity,
                saber_slot_f_hop_landing_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            action->action_phase++;
        }
        break;

    case 3:
        if (map_entity->frameTable == saber_frame_set_8) {
            break;
        }
        map_entity->frameTable = saber_frame_set_8;
        select_sprite_entry(
            map_entity,
            saber_frame_set_8[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        break;
    }
    action_ticks = (u16)action->action_timer - 1;
    action->action_timer = action_ticks;
    if ((action_ticks << 16) > 0) {
        return;
    }

    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, map_entity->tile_x, map_entity->tile_y);
    spend_actor_mp(actor, 4);
    advance_status_timers(actor);

    globals = &g_dungeon_status;
    if (globals->activity_counts.parts.pending_movement_count != 0) {
        globals->activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->flags1C;
    if (actor_flags & 0x2000) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & 0x410)) {
        if (actor_flags & 0x20000) {
            actor->facing = get_rounded_facing_and_rounding_flag(
                map_entity->tile_x,
                map_entity->tile_y,
                reference_tile_object.tile_x,
                reference_tile_object.tile_y,
                &direction_aux);
        }
    }
    if ((check_actor_floor_trap(map_entity, actor) << 16) > 0) {
        action->unk_8C.handler = D_8016B728;
        on_actor_status_updated(actor);
    }
}
