#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/picket.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/data.h"




/* Updates the actor action sequence, including movement, landing, and recovery. */
/* Starts a targeted spell with two effect groups, animates a backward leap and landing squash, then
 * returns to its tile. */
void update_picket_spell_leap(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 dir_offset;
    u16 angle;
    u32 action_index;
    s16 *dir_x_table;
    s32 dir_x;
    s32 dir_y;
    u16 timer;
    u32 state;
    u8 *selector;
    s32 special;
    s32 tail_state; /* The value stored by the shared state store is held in the local tail_state to match the original. */
    u16 position[3];

    dir_x_table = dir_step_x;
    angle = actor->facing;
    dir_offset = angle >> 8;
    dir_offset = (dir_offset & 0xE) >> 1;
    dir_x = dir_x_table[dir_offset];
    dir_y = dir_step_y[dir_offset];
    timer = action->action_timer;
    state = action->action_phase;
    action->action_timer = timer - 1;
    special = 0;
    switch (state) {

    case 0:
        action->tail.scratch.picket.launch_height = motion->z.w.i;
        if ((actor->flags1C) & ACTOR_PLAYER_SIDE) {
            u16 action_kind;

            action_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            action_index = action_kind - 1;
            switch (action_index) {
            case 6:
                special = 1;
            /* fallthrough */
            case 2:
                selector = &actor->abilities[2].id;
                break;
            case 5:
                special = 1;
            /* fallthrough */
            case 1:
                selector = &actor->abilities[1].id;
                break;
            case 4:
                special = 1;
            /* fallthrough */
            case 0:
                selector = &actor->abilities[0].id;
                break;
            case 3:
            default:
                selector = 0;
            }
        } else {
            u16 action_kind;

            action_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
            case 3:
                selector = &actor->abilities[2].id;
                break;
            case 2:
                selector = &actor->abilities[1].id;
                break;
            case 1:
                selector = &actor->abilities[0].id;
                break;
            default:
                selector = 0;
            }
        }

        if (*selector != 0) {
            ActorRecord *owner;
            u16 use_owner;
            SpriteFrameState *move_result;

            action->action_state_flags &= 0xFF7F;
            use_owner = special;
            if (use_owner) {
                owner = primary_actor_record;
                actor->target = owner;
                move_result = NODE_HEADER(owner)->sprite;
                actor->target_tile_x = move_result->tile_x;
                actor->target_tile_y = move_result->tile_y;
            } else {
                dir_offset = *selector;
                if (item_action_definitions[dir_offset].kind == 2) {
                    owner = actor->target;
                    if (owner != 0) {
                        move_result = NODE_HEADER(owner)->sprite;
                        actor->target_tile_x = move_result->tile_x;
                        actor->target_tile_y = move_result->tile_y;
                    }
                } else {
                    actor->target = scan_actor_along_heading(actor,
                        sprite->tile_x,
                        sprite->tile_y,
                        actor->facing, 16);
                    actor->target_tile_x = abs(actor->target_tile_x);
                    actor->target_tile_y = abs(actor->target_tile_y);
                }
            }

            {
                void *move_actor;

                move_actor = actor;
                position[0] = ((u16)motion->x.w.i);
                position[1] = ((u16)motion->y.w.i);
                position[2] = ((u16)motion->z.w.i);
                move_result = create_actor_spell_effect(move_actor, selector, special,
                                            &action->action_state_flags);
            }
            if (!move_result) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x703);
            create_two_effect_groups(motion, sprite, actor, 10);
            action->height_offset.value = 0;
            action->action_timer = 2;
            action->action_state_flags |= 8;
            {
                s32 back_x;
                s32 back_y;

                back_x = -dir_x;
                back_y = -dir_y;
                motion->velocity_x.v =
                    (back_x << 18) + (back_x << 19);
                motion->velocity_y.v =
                    (back_y << 18) + (back_y << 19);
            }
            motion->velocity_z.v = 0xFFF30000;
            {
                tail_state = action->action_phase;
                tail_state++;
                action->action_phase = tail_state;
                return;
            }
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        {
            ActorRecord *owner;

            owner = primary_actor_record;
            g_dungeon_status.active_actor = 0;
            owner->unk_A4.halves.high--;
        }
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        action->unk_8C.handler = update_picket_behavior;
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case 1:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 16;
            action->action_state_flags |= 0x80;
            return;
        }
        if (action->action_timer <= 0) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_z.v = 0;
            motion->velocity_x.v = dir_x << 18;
            motion->velocity_y.v = dir_y << 18;
            motion->velocity_z.v = 0xFFF30000;
            {
                action->action_phase = action->action_phase + 1;
                return;
            }
        }
        motion->velocity_x.v *= 2;
        motion->velocity_y.v *= 2;
        return;

    case 2:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        action->action_phase++;

    /* fallthrough */
    case 3:
        motion->velocity_z.v += 0x30000;
        if (!((sprite->frame_index == 4 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            return;
        }
        {
            motion->velocity_x.v = dir_x << 19;
            motion->velocity_y.v = dir_y << 19;
            action->action_state_flags |= 0x80;
            action->action_phase++;
            return;
        }

    case 4:
        motion->velocity_z.v += 0x20000;
        if (!(((actor->flags1C) & ACTOR_GROUNDED) && (motion->z.w.i <= action->tail.scratch.picket.launch_height))) {
            if (motion->z.w.i <= action->tail.scratch.picket.launch_height) {
                return;
            }
        }
        {
            u8 *effect;

            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            action->action_timer = 4;
            sprite->scale_x = 0x1400;
            sprite->scale_y = 0x0C00;
            effect = picket_frame_set_1;
            sprite->frameTable = effect;
            select_sprite_entry(sprite,
                effect[VIEW_DIRECTION(actor->facing)],
                0);
            action->action_state_flags &= 0xFFF7;
            action->action_phase++;
            return;
        }

    case 5:
    {
        s32 ticks;
        s32 ticks_squared;

        ticks = action->action_timer;
        ticks_squared = ticks * ticks;
        ticks = 0x1000 + ticks_squared * 300;
        sprite->scale_x = ticks;
        sprite->scale_y = 0x1000 - ticks_squared * 200;
    }
        if (action->action_timer > 0) {
            return;
        }
        sprite->frameTable = picket_frame_set_2;
        select_sprite_entry(sprite,
            picket_frame_set_2[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_timer = 10;
        action->action_phase = action->action_phase + 1;
        return;

    case 6:
    {
        s32 current_coord;
        {
            s32 tile_coord;

            tile_coord = sprite->tile_x;
            current_coord = motion->x.w.i;
            tile_coord = tile_coord << 6;
            current_coord -= 0x20;
            motion->velocity_x.v =
                (tile_coord - current_coord) << 14;
        }
        {
            s32 tile_coord;
            s32 target_coord;

            tile_coord = sprite->tile_y;
            current_coord = motion->y.w.i;
            tile_coord <<= 6;
            target_coord = tile_coord;
            current_coord -= 0x20;
            motion->velocity_y.v =
                (target_coord - current_coord) << 14;
        }
    }
        if (action->action_timer > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sprite->flags |= SPRITE_ANIM_DONE;
        action->action_phase = 16;
        return;

    case 16:
    {

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != picket_frame_set_1) {
            sprite->frameTable = picket_frame_set_1;
            select_sprite_entry(sprite,
                picket_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
        }
        if ((g_dungeon_status.active_actor) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        action->unk_8C.handler = update_picket_behavior;
        advance_status_timers(actor);
        if (actor->pending_turn_updates > 0) {
            actor->pending_turn_updates--;
        }
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    }
    /* fallthrough */
    default:
        return;
    }
}
