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
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"




#include "dungeon/data.h"
#include "dungeon/monster/battnel.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/actor/state_ids.h"

/* Advances an actor motion through setup, playback, and completion. */
void advance_battnel_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR effect_pos;
    ActorAbility *ability;
    s16 special_motion;
    ActorRecord *target;
    DungeonGlobalStatus *action_state;
    SpriteFrameState *target_sprite;
    u8 *direction_table;

    special_motion = 0;
    switch (body->action_phase) {
    case ACTOR_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                special_motion = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                special_motion = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                special_motion = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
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
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (special_motion != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                target = actor->creature.target;
                if (target != 0) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->creature.target =
                    scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y,
                                  actor->creature.facing, SPELL_CAST_SCAN_TILES);
                actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
            }
            effect_pos.vx = position->x.w.i;
            effect_pos.vy = position->y.w.i;
            effect_pos.vz = position->z.w.i;
            position = create_actor_spell_effect(actor, ability, special_motion, &body->action_state_flags);
            if (position == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            create_two_row_object_group(&effect_pos, (ability->id - 1) % 3);
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_battnel_turn_action;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
                                /* fallthrough */
    case ACTOR_SPELL_FINISH:
        if ((sprite->frame_index == 4 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x6;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        direction_table = battnel_direction_frames;

        if (sprite->frameTable != direction_table) {
            SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        }
        action_state = &g_dungeon_status;
        if (action_state->active_actor != 0) {
            return;
        }
        action_state->activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = update_battnel_turn_action;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;
    }
}
