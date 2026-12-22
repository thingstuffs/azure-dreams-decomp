#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/audio_commands.h"
#include "dungeon/monster/hikewne.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/monster/hikewne_frames.h"
#include "shared/actor_action_flags.h"

   /* the 0x14 bytes before active in advance_item_use_and_cleanup, addressed as active[-1] */

/* Advance item use through effect activation, actor animation, and cleanup. */
/* Starts a targeted spell, waits for loading, emits directional effects, and restores the actor after
 * either sequence. */
void advance_item_use_and_cleanup(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *actor, ActorRecord *item)
{
    register u8 *effect_slot;
    s16 is_special;
    s32 effect_special;
    s16 next_state;
    u8 state;
    ActorRecord *target;
    SpriteFrameState *linked;
    s16 timer_8;
    s16 timer_7;
    s16 timer_6;
    u8 *model;
    s16 timer_5;
    s16 timer_4;
    s16 timer_3;
    s16 timer_2;

    is_special = 0;
    state = action->action_phase;
    switch (state) {
    case 0:
        if (item->flags1C & ACTOR_PLAYER_SIDE) {
            u32 kind_index;

            kind_index = (item->action_flags & ACTOR_ACTION_CODE_MASK) - 1;
            switch (kind_index) {
            case 6:
                is_special = 1;
            /* fallthrough */
            case 2:
                effect_slot = &item->abilities[2].id;
                break;
            case 5:
                is_special = 1;
            /* fallthrough */
            case 1:
                effect_slot = &item->abilities[1].id;
                break;
            case 4:
                is_special = 1;
            /* fallthrough */
            case 0:
                effect_slot = &item->abilities[0].id;
                break;
            default:
                effect_slot = 0;
                break;
            }
        } else {
            s32 item_kind;

            item_kind = item->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (item_kind) {
            case 3:
                effect_slot = &item->abilities[2].id;
                break;
            case 2:
                effect_slot = &item->abilities[1].id;
                break;
            case 1:
                effect_slot = &item->abilities[0].id;
                break;
            default:
                effect_slot = 0;
                break;
            }
        }

        if (*effect_slot != 0) {
            s32 special_target;

            action->action_state_flags &= 0xFF7F;

            special_target = is_special;
            if (special_target != 0) {
                target = primary_actor_record;
                item->target = target;
                linked = NODE_HEADER(target)->sprite;
                item->target_tile_x = linked->tile_x;
                item->target_tile_y = linked->tile_y;
            } else {
                u8 effect_id;

                effect_id = *effect_slot;
                if (item_action_definitions[effect_id].kind == 2) {
                    target = item->target;
                    if (target != 0) {
                        linked = NODE_HEADER(target)->sprite;
                        item->target_tile_x = linked->tile_x;
                        item->target_tile_y = linked->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    target = scan_actor_along_heading(
                        item, actor->tile_x, actor->tile_y,
                        item->facing, 0x10);
                    item->target = target;
                    dx = abs(item->target_tile_x);
                    dy = abs(item->target_tile_y);
                    item->target_tile_x = dx;
                    item->target_tile_y = dy;
                }
            }

            effect_special = is_special;
            if (create_actor_spell_effect(item, effect_slot, effect_special, &action->action_state_flags) == 0) {
                return;
            }
            action->action_timer = 0;
            action->action_phase++;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if ((u32)(*effect_slot - 0x2E) >= 3) {
                return;
            }
            if (effect_special == 1) {
                return;
            }
            action->action_phase = 0x10;
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, actor->tile_x, actor->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->unk_A4.halves.high--;
        advance_status_timers(item);
        item->pending_turn_updates--;
        action->unk_8C.handler = update_hikewne_actor_behavior;
        item->target_tile_y = 0;
        item->target_tile_x = 0;
        item->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case 1:
        if (get_cd_command_queue_depth()) {
            actor->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        actor->flags &= ~SPRITE_ANIM_PAUSED;
        action->action_phase++;

    /* fallthrough */
    case 2:
        timer_8 = action->action_timer;
        action->action_timer = timer_8 + 1;
        if ((s16)timer_8 < 8) {
            if (!(actor->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        next_state = action->action_phase;
        action->action_timer = 0;
        next_state++;
        action->action_phase = next_state;
        return;

    case 3:
        if (action->unk_A0.parts.high != 0) {
            s16 timer;

            timer = action->action_timer;
            action->action_timer = timer + 1;
            if ((s16)timer < 15) {
                if (!(actor->flags & SPRITE_OFFSCREEN)) {
                    return;
                }
            }
        }
        action->action_timer = 0;
        action->action_phase++;
        play_sound_if_enabled(0x703);
        (actor->frameTable) = hikewne_item_use_direction_frames;
        select_sprite_entry(actor,
            hikewne_item_use_direction_frames[VIEW_DIRECTION(item->facing)],
            0);
        return;

    case 4:
        create_tracking_fade_sprite(action, motion, actor, item);

        timer_7 = action->action_timer;
        action->action_timer = timer_7 + 1;
        if ((s16)timer_7 < 3) {
            if (!(actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        actor->flags |= SPRITE_ANIM_PAUSED;
        action->action_phase++;
        return;

    case 5:
        actor->flags |= SPRITE_ANIM_PAUSED;

        timer_6 = action->action_timer;
        action->action_timer = timer_6 + 1;
        if ((s16)timer_6 < 10) {
            if (!(actor->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        action->action_timer = 0;
        action->action_phase++;
        actor->flags &= ~SPRITE_ANIM_PAUSED;
        return;

    case 6:
        action->action_timer = 0;
        action->action_state_flags |= 0x80;
        action->action_phase++;
        return;

    case 7:
        if (!(actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, actor->tile_x, actor->tile_y);
        action->action_phase++;
        if (actor->frameTable == hikewne_direction_frames) {
            return;
        }
        model = hikewne_direction_frames;

        (actor->frameTable) = model;
        select_sprite_entry(actor,
            model[VIEW_DIRECTION(item->facing)],
            0);
        action->unk_9E = 0;
        action->height_offset.parts.high = -0x20;
        return;

    case 8:
        if ((g_dungeon_status.active_actor) != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        action->unk_8C.handler = update_hikewne_actor_behavior;
        advance_status_timers(item);
        item->target_tile_y = 0;
        item->target_tile_x = 0;
        item->pending_turn_updates--;
        item->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;

    case 16:
        if (get_cd_command_queue_depth()) {
            actor->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        actor->flags &= ~SPRITE_ANIM_PAUSED;
        action->action_phase++;

    /* fallthrough */
    case 17:
        timer_5 = action->action_timer;
        action->action_timer = timer_5 + 1;
        if ((s16)timer_5 < 8 &&
            !(actor->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        next_state = action->action_phase;
        action->action_timer = 0;
        next_state++;
        action->action_phase = next_state;
        return;

    case 18:
        if (action->unk_A0.parts.high != 0) {
            s16 timer;

            timer = action->action_timer;
            action->action_timer = timer + 1;
            if ((s16)timer < 15 &&
                !(actor->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        action->action_timer = 0;
        action->action_phase++;
        play_sound_if_enabled(0x703);
        actor->frameTable = hikewne_item_use_direction_frames;
        select_sprite_entry(actor,
            hikewne_item_use_direction_frames[VIEW_DIRECTION(item->facing)],
            0);
        return;

    case 19:
        create_tracking_fade_sprite(action, motion, actor, item);

        timer_4 = action->action_timer;
        action->action_timer = timer_4 + 1;
        if ((s16)timer_4 < 2 &&
            !(actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        actor->flags |= SPRITE_ANIM_PAUSED;
        next_state = action->action_phase;
        next_state++;
        action->action_phase = next_state;
        return;

    case 20:
        actor->flags |= SPRITE_ANIM_PAUSED;
        if ((action->action_timer) < 5) {
            create_tracking_fade_sprite(action, motion, actor, item);
        }

        timer_3 = action->action_timer;
        action->action_timer = timer_3 + 1;
        if ((s16)timer_3 < 10 &&
            !(actor->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        action->action_timer = 0;
        action->action_phase++;
        actor->flags &= ~SPRITE_ANIM_PAUSED;
        action->action_state_flags |= 0x80;
        return;

    case 21:
        if (!(actor->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        action->action_timer = 0;
        action->action_phase++;

        (actor->frameTable) = hikewne_frame_set_17;
        select_sprite_entry(actor,
            hikewne_frame_set_17[
                VIEW_DIRECTION(item->facing)],
            0);
        return;

    case 22:
        timer_2 = action->action_timer;
        action->action_timer = timer_2 + 1;
        if ((s16)timer_2 < 5) {
            return;
        }
        next_state = action->action_phase;
        action->action_timer = 0;
        next_state++;
        action->action_phase = next_state;
        return;

    case 23:
        next_state = 6;
        action->action_timer = 0;
        action->action_phase = next_state;
        return;
    default:
        return;
    }

}
