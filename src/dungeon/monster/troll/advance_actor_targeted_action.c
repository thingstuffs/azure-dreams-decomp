#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/troll.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "sdk/libc.h"
#include "dungeon/data.h"


/* Updates an actor's action state, target coordinates, animation, and completion. */
/* Starts a targeted Troll spell, emits ten particles per casting tick and a flash, then restores the
 * current item's idle frames. */
void advance_actor_targeted_action(ActorRecord *action, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteFrameState *target_sprite;
    s32 state;
    register s32 use_player_target;
    s32 kind;
    u8 *move;
    ActorRecord *target;
    s32 target_x;
    s32 target_y;
    u16 ticks_left;
    s16 *flash_ticks;
    s32 step;
    u8 *anim_table;
    void *current_anim;
    s32 delay_slot;
    DungeonGlobalStatus *control;

    state = action->action_phase;
    use_player_target = 0;
    switch (state) {
    case 0:
        if ((actor->flags1C) & ACTOR_PLAYER_SIDE) {
            kind = (actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1;
            switch (kind) {
            case 6:
                use_player_target = 1;
                /* fall through */
            case 2:
                move = &actor->abilities[2].id;
                break;
            case 5:
                use_player_target = 1;
                /* fall through */
            case 1:
                move = &actor->abilities[1].id;
                break;
            case 4:
                use_player_target = 1;
                /* fall through */
            case 0:
                move = &actor->abilities[0].id;
                break;
            default:
                move = 0;
                break;
            }
        } else {
            kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind) {
            case 3:
                move = &actor->abilities[2].id;
                break;
            case 2:
                move = &actor->abilities[1].id;
                break;
            case 1:
                move = &actor->abilities[0].id;
                break;
            default:
                move = 0;
                break;
            }
        }
        if (*move != 0) {
            action->action_state_flags &= 0xFF7F;
            if (use_player_target != 0) {
                target = primary_actor_record;
                actor->target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else if (item_action_definitions[*move].kind == 2) {
                target = actor->target;
                if (target != 0) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->target_tile_x = target_sprite->tile_x;
                    actor->target_tile_y = target_sprite->tile_y;
                }
            } else {
                target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->facing,
                    0x10);
                actor->target = target;
                actor->target_tile_x =
                abs(actor->target_tile_x);
                actor->target_tile_y =
                abs(actor->target_tile_y);

            }

            if (create_actor_spell_effect(actor, move, use_player_target,
                &action->action_state_flags) == 0) {
                return;
            }
            action->action_timer = 0x16;
            action->tail.scratch.troll.flash_radius = 0xE;
            action->action_phase++;
            return;
        }

        transform->velocity_z.v = 0;
        transform->velocity_y.v = 0;
        transform->velocity_x.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        dungeon_status_active_actor_alias = 0;
        {
            s16 *counter = &primary_actor_record->unk_A4.halves.high;
            (*counter)--;
        }
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        action->unk_8C.handler = update_troll_behavior;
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
        action->action_phase++;
        play_sound_if_enabled(0x703);

    case 2:
        step = 0;
        flash_ticks = &action->tail.scratch.troll.flash_radius;
        if (!(action->action_timer & 1) && *flash_ticks != 0) {
            (*flash_ticks)--;
        }
        for (step = 0; step < 10; step++) {
            spawn_random_color_burst_particle(action, transform, sprite, actor);
        }

        if (action->action_timer == 0x16) {
            spawn_growing_rotating_flash(action, transform, sprite);
        }
        ticks_left = action->action_timer - 1;
        action->action_timer = ticks_left;
        if ((s32)(ticks_left << 16) > 0 &&
            !(sprite->flags & 0xE000)) {
            return;
        }
        action->action_state_flags |= 0x80;
        action->action_phase++;
        return;

    case 3:
        if (dungeon_status_active_actor_alias == 0) {
            action->action_timer = 0;
        }
        if (!(sprite->flags & 0xE000)) {
            return;
        }

        transform->velocity_z.v = 0;
        transform->velocity_y.v = 0;
        transform->velocity_x.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);

        kind = actor->carried_item.subtype;
        switch (kind) {
        case 0xD:
            current_anim = sprite->frameTable;
            anim_table = troll_frame_set_1;
            if (current_anim != anim_table) {
                (sprite->frameTable) = anim_table;
                select_sprite_entry(sprite,
                    *((((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7) + anim_table), 0);
            }

            control = &g_dungeon_status;
            break;
        case 0xE:
            current_anim = sprite->frameTable;
            anim_table = troll_frame_set_2;
            if (current_anim != anim_table) {
                (sprite->frameTable) = anim_table;
                select_sprite_entry(sprite,
                    *((((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7) + anim_table), 0);
            }

            control = &g_dungeon_status;
            break;
        case 0xF:
            current_anim = sprite->frameTable;
            anim_table = troll_frame_set_3;
            if (current_anim != anim_table) {
                (sprite->frameTable) = anim_table;
                select_sprite_entry(sprite,
                    *((((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7) + anim_table), 0);
            }

            control = &g_dungeon_status;
            break;
        default:
            control = &g_dungeon_status;
            break;
        }
        if (control->active_actor != 0) {
            return;
        }
        control->activity_counts.parts.pending_action_count--;
        action->unk_8C.handler = update_troll_behavior;
        advance_status_timers(actor);
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        actor->pending_turn_updates--;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;
    default:
        break;
    }
}
