#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/data.h"


#include "dungeon/monster/u_boat.h"
#include "modules/dungeon_ovl_7f43f800_p01.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"


/* Advances an actor's item action, spawning its visual effect and restoring idle state. */
/* Starts a targeted spell, creates a directional sprite copy at frame 3, signals it at frame 19, then
 * updates status. */
void update_u_boat_spell_cast(ActorRecord *actor_state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s16 use_player;
    ActorAbility *ability;
    s32 offset_x;

    use_player = 0;
    switch (actor_state->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                use_player = 1;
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
            s32 use_player_test;
            ActorRecord *linked_actor;

            actor_state->action_state_flags &= ~ACTION_SPELL_RELEASED;
            use_player_test = use_player;
            if (use_player_test != 0) {
                SpriteFrameState *linked_sprite;

                linked_actor = primary_actor_record;
                actor->creature.target = linked_actor;
                linked_sprite = NODE_HEADER(linked_actor)->sprite;
                actor->creature.target_tile_x = linked_sprite->tile_x;
                offset_x = linked_sprite->tile_y;
                actor->creature.target_tile_y = offset_x;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                linked_actor = actor->creature.target;
                if (linked_actor != 0) {
                    SpriteFrameState *linked_sprite;

                    linked_sprite = NODE_HEADER(linked_actor)->sprite;
                    actor->creature.target_tile_x = linked_sprite->tile_x;
                    offset_x = linked_sprite->tile_y;
                    actor->creature.target_tile_y = offset_x;
                }
            } else {
                s32 offset_y;

                s32 abs_x;
                actor->creature.target = scan_actor_along_heading(actor,
                                       sprite->tile_x,
                                       sprite->tile_y,
                                       actor->creature.facing, SPELL_CAST_SCAN_TILES);
                abs_x = abs(actor->creature.target_tile_x);
                offset_y = abs(actor->creature.target_tile_y);
                actor->creature.target_tile_x = abs_x;
                actor->creature.target_tile_y = offset_y;
            }

            if (create_actor_spell_effect(actor, ability, use_player,
                              &actor_state->action_state_flags) == 0) {
                return;
            }
            actor_state->action_timer = 0;
            actor_state->action_phase++;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        actor_state->action_callback.handler = update_actor_turn_and_action;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        actor_state->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
                        /* fall through */

    case ACTOR_HELD_SPELL_RELEASE:
    {
        actor_state->action_timer++;
        if (actor_state->action_timer == 3) {
            ObjectNodeHeader *effect;

            effect = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            if (effect != 0) {
                ActorItemActionEffectBody *effect_state;
                SpriteFrameState *effect_sprite;
                ObjectPosition *effect_pos;
                u8 *anim_table;
                u8 *anim_entry;
                s8 *height_offsets;
                s32 direction_index;

                effect_state = NODE_BODY(effect);
                effect_state->ticks_remaining = 0x10;
                effect->update_callback = update_facing_and_spawn_sprite_on_expiry;
                effect_state->reference_position = motion;
                effect_state->direction_index = actor->creature.facing;
                effect_sprite = effect->sprite;
                *effect_sprite = *sprite;
                effect_sprite->scale_x = effect_sprite->scale_y = ONE;
                effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b =
                    COLOR_NEUTRAL_LEVEL;
                register_node(effect, project_sprite_chain);

                anim_table = u_boat_item_action_effect_direction_frames;
                effect_sprite->frameTable = anim_table;
                anim_entry = &anim_table[VIEW_DIRECTION(actor->creature.facing)];
                select_sprite_entry(effect_sprite, *anim_entry, 0);
                effect_sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

                direction_index = VIEW_DIRECTION(actor_state->creature.facing);
                height_offsets = view_direction_depth_biases;
                effect_sprite->depth_bias = -(height_offsets[direction_index] * 4);
                effect_state->direction_index =
                    FACING_DIRECTION(actor_state->creature.facing);
                effect_state->facing_angle = actor_state->creature.facing;

                effect_pos = effect->position;
                effect_pos->x.w.i = motion->x.w.i;
                effect_pos->y.w.i = motion->y.w.i;
                effect_pos->z.w.i = motion->z.w.i;
            }
        }

        if (actor_state->action_timer == 0x10) {
            u8 *anim_table;
            s32 direction_index;

            anim_table = uboat_default_frames;
            sprite->frameTable = anim_table;
            direction_index = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, anim_table[direction_index], 3);
            if (actor_state->tail.scratch.u_boat.state == 0) {
                create_owner_linked_directional_object(actor_state, motion, sprite);
            }
        }

        if (actor_state->action_timer == 0x13 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            actor_state->action_state_flags |= ACTION_SPELL_RELEASED;
            play_sound_if_enabled(0x81B);
        }

        if (actor_state->action_timer < 0x19 &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        actor_state->action_phase++;
        return;
    }

    case ACTOR_HELD_SPELL_FINISH:
    {
        DungeonGlobalStatus *action_status;

        action_status = &g_dungeon_status;
        if (action_status->active_actor != 0) {
            return;
        }
        actor_state->action_timer = 0;
        if (action_status->active_actor != 0) {
            return;
        }
        action_status->activity_counts.parts.pending_action_count--;
        actor_state->action_callback.handler = update_actor_turn_and_action;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    }
    }
}
