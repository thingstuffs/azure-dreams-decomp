#include "shared/actor_status_flags.h"
#include "dungeon/monster/garuda.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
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
#include "dungeon/actor.h"
#include "sdk/libgte.h"
#include "dungeon/monster/garuda_frames.h"
#include "dungeon/monster/garuda/direction_frames.h"


/* Advance a timed movement animation, snap the entity to its tile, and finish the action. */
void complete_timed_tile_movement(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s32 direction_work[2];
    s32 state;
    s32 move_ticks;
    s32 target_x;
    s32 world_x;
    s32 arc_base;
    s32 arc_offset;
    s32 world_y;
    s32 height_offset;
    s32 next_move_ticks;
    s32 entity_mask;
    s32 action_ticks;
    s32 entity_flags;
    s32 facing_index;
    DungeonGlobalStatus *global_base;

    state = action->action_phase;
    switch (state) {
    case 0:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        (sprite->frameTable) = garuda_tile_move_start_frames;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
        select_sprite_entry(sprite, garuda_tile_move_start_frames[facing_index & 7], 0);
        action->action_state_flags |= 8;
        entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->tail.scratch.garuda.move_ticks = 5;
        action->unk_A0.value = 0;
        action->action_phase++;
        break;
    case 1:
        action->height_offset.value += 0xC0000;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        (sprite->frameTable) = garuda_tile_move_raised_frames;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
        select_sprite_entry(sprite, garuda_tile_move_raised_frames[facing_index & 7], 0);
        action->action_state_flags |= 8;
        entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->tail.scratch.garuda.move_ticks = 5;
        action->unk_A0.value = 0;
        action->height_offset.value -= 0x400000;
        action->action_phase++;
                        /* fall through */
    case 2:
        move_ticks = action->tail.scratch.garuda.move_ticks;
        action->height_offset.value -= action->unk_A0.value;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            world_x = motion->x.w.i;
            target_x <<= 6;
            world_x -= 0x20;
            motion->velocity_x.v = ((target_x - world_x) << 16) / move_ticks;

            world_y = motion->y.w.i;
            world_y -= 0x20;
            motion->velocity_y.v =
                (((sprite->tile_y << 6) - world_y) << 16) /
                action->tail.scratch.garuda.move_ticks;

            arc_base = (0 - rsin(action->tail.scratch.garuda.move_ticks * 0x199)) << 10;
            action->unk_A0.value = arc_base + (arc_base >> 1);
        }

        height_offset = action->height_offset.value;
        arc_offset = action->unk_A0.value;
        next_move_ticks = (unsigned short)action->tail.scratch.garuda.move_ticks;
        height_offset += arc_offset;
        next_move_ticks -= 1;
        action->tail.scratch.garuda.move_ticks = next_move_ticks;
        action->height_offset.value = height_offset;
        if ((next_move_ticks << 16) < 0) {

            entity_mask = 0x08000000;
            action->height_offset.value = 0;
            action->action_state_flags &= 0xFFF7;
            entity->flags1C |= entity_mask;
            (sprite->frameTable) = garuda_frame_set_4;
            facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
            select_sprite_entry(sprite, garuda_frame_set_4[facing_index & 7], 0);
            action->action_phase++;
        }
                        /* fall through */
    case 3:
        if (!(entity->flags1C & ACTOR_GROUNDED)) {
            break;
        }
        action->action_state_flags &= 0xFFF7;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        (sprite->frameTable) = garuda_frame_set_4;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
        select_sprite_entry(sprite, garuda_frame_set_4[facing_index & 7], 0);
        action->action_phase++;

        break;
    default:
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
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(entity, 4);
    advance_status_timers(entity);

    global_base = &g_dungeon_status;
    if (global_base->activity_counts.parts.pending_movement_count != 0) {
        global_base->activity_counts.parts.pending_movement_count--;
    }

    entity_flags = entity->flags1C;
    if (entity_flags & ACTOR_PLAYER_SIDE) {
        if (entity->action_flags & ACTOR_ACTION_PENDING) {
            entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(entity_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (entity_flags & ACTOR_PLAYER_AWARE) {
            entity->facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, direction_work);
        }
    }
    action->unk_8C.handler = update_creature_animation_action;
    on_actor_status_updated(entity);
}
