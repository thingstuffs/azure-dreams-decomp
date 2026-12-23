#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/expanding_fade.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"


/* Sparse views for fields not covered by the existing record types. */



/* Advances an actor's action state, updating its target, animation, and completion. */
/* Starts a targeted Beldo spell, emits a sprite effect during its casting sequence, then recenters and
 * updates status. */
void advance_actor_action_and_target(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 is_special = 0;
    u8 *action_entry;
    s32 kind;
    SpriteFrameState *target_sprite;
    u32 kind_index;
    u16 ticks;
    s32 next_ticks;
    void *target_link;

    switch (body->action_phase) {
    case 0:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            kind_index = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind_index) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                action_entry = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                action_entry = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                action_entry = &actor->abilities[0].id;
                break;
            default:
                action_entry = 0;
                break;
            }
        } else {
            kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind) {
            case TURN_ACTION_ABILITY_3:
                action_entry = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                action_entry = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                action_entry = &actor->abilities[0].id;
                break;
            default:
                action_entry = 0;
                break;
            }
        }
        if (*action_entry != 0) {
            u8 use_player_target;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            use_player_target = is_special;

            if (use_player_target) {
                target_link = primary_actor_record;
                actor->target = target_link;
                target_sprite = NODE_HEADER(target_link)->sprite;

                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else if (item_action_definitions[*action_entry].kind == SPELL_AIM_TARGET) {
                target_link = actor->target;
                if (target_link != 0) {
                    target_sprite = NODE_HEADER(target_link)->sprite;

                    actor->target_tile_x = target_sprite->tile_x;
                    actor->target_tile_y = target_sprite->tile_y;
                }
            } else {
                s32 abs_x;
                s32 abs_y;
                actor->target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->facing,
                    0x10);
                abs_x = abs(actor->target_tile_x);
                abs_y = abs(actor->target_tile_y);
                actor->target_tile_x = abs_x;
                actor->target_tile_y = abs_y;
            }
            if (create_actor_spell_effect(actor, action_entry, is_special, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = &update_beldo_turn_action;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case 1:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(0x703);

    /* fallthrough */
    case 2:
        ticks = body->action_timer;
        next_ticks = ticks + 1;
        body->action_timer = next_ticks;
        if ((s16)ticks < 8 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0; body->action_phase++;
        return;

    case 3:
        if (body->action_work.parts.high != 0) {
            ticks = body->action_timer;
            next_ticks = ticks + 1;
            body->action_timer = next_ticks;
            if ((s16)ticks < 15 && !(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        body->action_timer = 0;
        body->action_phase++;
        play_sound_if_enabled(0x703);
        sprite->frameTable = beldo_spell_direction_frames;
        select_sprite_entry(
            sprite,
            beldo_spell_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        return;

    case 4:
        create_beldo_expanding_fade(body, motion, sprite, actor);
        ticks = body->action_timer;
        next_ticks = ticks + 1;
        body->action_timer = next_ticks;
        if ((s16)ticks < 3 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case 5:
        sprite->flags |= SPRITE_ANIM_PAUSED;
        ticks = body->action_timer;
        next_ticks = ticks + 1;
        body->action_timer = next_ticks;
        if ((s16)ticks < 10 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        return;

    case 6:
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_timer = 0;
        body->action_phase++;
        return;

    case 7:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        body->action_phase++;
        if (sprite->frameTable == beldo_frame_set_1) {
            return;
        }
        sprite->frameTable = beldo_frame_set_1;
        select_sprite_entry(
            sprite,
            beldo_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_count = 0;
        body->height_offset.parts.high = -0x20;
        return;

    case 8:
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = &update_beldo_turn_action;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
