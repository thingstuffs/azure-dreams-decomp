#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_links.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/beldo_large.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/monster/beldo_large_frames.h"
#include "dungeon/actor/state_ids.h"

/* Advances the selected actor action through targeting, animation, and cleanup. */
/* Starts Beldo's targeted spell with an eight-tick casting wait, then restores the current form's idle
 * frames and status. */
void update_large_beldo_spell_cast(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 action_state;
    ActorAbility *ability;
    u8 *direction_table;
    SpriteFrameState *target_sprite;
    DungeonGlobalStatus *status_block;
    s32 target_mode;
    s32 flagged_action;
    s32 action_kind;
    ActorRecord *target;
    s32 target_y;
    s32 magnitude_x;
    s16 mode_copy;
    u8 *current_table;

    action_state = body->action_phase;
    target_mode = 0;

    switch (action_state) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            flagged_action = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (flagged_action) {
            case TURN_ACTION_COMBINED_3:
                target_mode = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                target_mode = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                target_mode = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            action_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        }
        if (ability->id != 0) {
            s32 action_flags = body->action_state_flags & ~ACTION_SPELL_RELEASED;
            body->action_state_flags = action_flags;
            mode_copy = target_mode;
            if (mode_copy != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 *action_defs = spell_definitions;
                u8 *definition = action_defs + ability->id * 20;
                if (definition[0x12] == 2) {
                    target = actor->creature.target;
                    if (target != 0) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    actor->creature.target = scan_actor_along_heading(
                        actor,
                        sprite->tile_x,
                        sprite->tile_y,
                        actor->creature.facing,
                        SPELL_CAST_SCAN_TILES);
                    magnitude_x = abs(actor->creature.target_tile_x);
                    target_y = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = magnitude_x;
                    actor->creature.target_tile_y = target_y;
                }
            }

            if (create_actor_spell_effect(actor, ability, target_mode,
                              &body->action_state_flags) != 0) {
                body->action_timer = 8;
                body->action_phase++;
            }
            return;
        }

        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_multi_form_actor_control;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
                        /* fall through */

    case ACTOR_HELD_SPELL_RELEASE:
        body->action_timer--;
        if (body->action_timer > 0 &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_phase++;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (g_dungeon_status.active_actor == 0) {
            body->action_timer = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);

        switch (body->tail.scratch.beldo_large.pose) {
        case BELDO_FORM_FIRST:
            current_table = sprite->frameTable;
            direction_table = beldo_initial_form_direction_frames;
            if (current_table != direction_table) {
                SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
            }
            break;
        case BELDO_FORM_UNUSED:
            current_table = sprite->frameTable;
            direction_table = beldo_variant_form_direction_frames;
            if (current_table != direction_table) {
                SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
            }
            break;
        case BELDO_FORM_SECOND:
            current_table = sprite->frameTable;
            direction_table = beldo_mid_form_direction_frames;
            if (current_table != direction_table) {
                SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
            }
            break;
        case BELDO_FORM_THIRD:
            current_table = sprite->frameTable;
            direction_table = beldo_final_form_direction_frames;
            if (current_table != direction_table) {
                SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
            }
            break;
        default:
            break;
        }

        status_block = &g_dungeon_status;
        if (status_block->active_actor != 0) {
            return;
        }
        status_block->activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_multi_form_actor_control;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;

    default:
        return;
    }
}
