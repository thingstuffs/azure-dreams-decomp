#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "dungeon/monster/garuda.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/data.h"




/* Starts the selected actor action, waits for completion, and resets its state. */
void cast_garuda_targeted_spell(ActorRecord *action_state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 *action_data;
    s32 phase;
    s32 is_special;
    ActorRecord *target;
    s16 x;
    s32 y;
    u16 position[3];

    phase = action_state->action_phase;
    is_special = 0;
    switch (phase) {
    case 0:
        if ((actor->flags1C) & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 7:
                is_special = 1;
            case 3:
                action_data = &actor->abilities[2].id;
                break;
            case 6:
                is_special = 1;
            case 2:
                action_data = &actor->abilities[1].id;
                break;
            case 5:
                is_special = 1;
            case 1:
                action_data = &actor->abilities[0].id;
                break;
            default:
                action_data = 0;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case 3:
                action_data = &actor->abilities[2].id;
                break;
            case 2:
                action_data = &actor->abilities[1].id;
                break;
            case 1:
                action_data = &actor->abilities[0].id;
                break;
            default:
                action_data = 0;
                break;
            }
        }
        if (*action_data != 0) {
            x = action_state->action_state_flags;
            x &= 0xFF7F;
            action_state->action_state_flags = x;
            x = is_special;
            if (x != 0) {
                target = primary_actor_record;
                actor->target = target;
                phase = NODE_HEADER(target)->sprite;
                actor->target_tile_x = ((SpriteFrameState *)phase)->tile_x;
                actor->target_tile_y = ((SpriteFrameState *)phase)->tile_y;
            } else if (item_action_definitions[*action_data].kind == 2) {
                target = actor->target;
                if (target != 0) {
                    phase = NODE_HEADER(target)->sprite;
                    actor->target_tile_x = ((SpriteFrameState *)phase)->tile_x;
                    actor->target_tile_y = ((SpriteFrameState *)phase)->tile_y;
                }
            } else {
                actor->target =
                    scan_actor_along_heading(actor,
                                  sprite->tile_x,
                                  sprite->tile_y,
                                  actor->facing, 0x10);
                {
                    s32 abs_x = abs(actor->target_tile_x);
                    s32 abs_y = abs(actor->target_tile_y);
                    actor->target_tile_x = abs_x;
                    actor->target_tile_y = abs_y;
                }
            }

            position[0] = ((u16)motion->x.w.i);
            position[1] = ((u16)motion->y.w.i);
            position[2] = ((u16)motion->z.w.i);
            if (create_actor_spell_effect(actor, action_data, is_special,
                              ((u8 *)action_state + 0x98)) == 0) {
                return;
            }
            sprite->flags &= 0xF7FF;
            create_two_row_object_group(position, (s16)(((s32)*action_data - 1) % 3));
            play_sound_if_enabled(0x703);
            action_state->action_phase++;
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->unk_A4.halves.high.u--;
        advance_status_timers(actor);
        (*(u8 *)&actor->pending_turn_updates)--;
        action_state->unk_8C.address = update_creature_animation_action;
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case 1:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= 0x800;
            return;
        }
        sprite->flags &= 0xF7FF;
        action_state->action_phase++;

    case 2:
        if (!((sprite->frame_index == 3) &&
              (sprite->flags & 0x1000)) &&
            !(sprite->flags & 0xE000)) {
            return;
        }
        action_state->action_state_flags |= 0x80;
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (*(u8 * *)&sprite->frameTable != garuda_frame_set_3) {
            sprite->frameTable = garuda_frame_set_3;
            select_sprite_entry(
                sprite,
                garuda_frame_set_3[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
        }
        {

            if ((g_dungeon_status.active_actor) != 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        sprite->flags &= 0xF7FF;
        action_state->unk_8C.address = update_creature_animation_action;
        advance_status_timers(actor);
        if (actor->pending_turn_updates > 0) {
            (*(u8 *)&actor->pending_turn_updates)--;
        }
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    default:
        return;
    }
}
