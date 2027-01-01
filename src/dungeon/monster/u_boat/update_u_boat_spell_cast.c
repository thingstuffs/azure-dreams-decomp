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
#include "dungeon/effect/sprite/directional_depth_bias.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/spell_ids.h"

/* Frame of uboat_direction_frames resumed during the spell. */
#define U_BOAT_SPELL_RESUME_FRAME 3 /* Resume the normal directional animation here during the spell */

/* Runs U-Boat's spell: casts the chosen ability, adds a sprite copy on the third tick, lets the spell go at the
 * nineteenth tick or when the animation loops, ends or goes off screen, then waits for the active actor to clear. */
void update_u_boat_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s16 combined_cast;
    ActorAbility *ability;
    s32 tile_y;

    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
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
                ability = NULL;
                break;
            }
        }

        if (ability->id != SPELL_NONE) {
            ActorRecord *linked_actor;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined_cast != SPELL_CAST_NORMAL) {
                SpriteFrameState *linked_sprite;

                linked_actor = primary_actor_record;
                actor->creature.target = linked_actor;
                linked_sprite = NODE_HEADER(linked_actor)->sprite;
                actor->creature.target_tile_x = linked_sprite->tile_x;
                tile_y = linked_sprite->tile_y;
                actor->creature.target_tile_y = tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                linked_actor = actor->creature.target;
                if (linked_actor != NULL) {
                    SpriteFrameState *linked_sprite;

                    linked_sprite = NODE_HEADER(linked_actor)->sprite;
                    actor->creature.target_tile_x = linked_sprite->tile_x;
                    tile_y = linked_sprite->tile_y;
                    actor->creature.target_tile_y = tile_y;
                }
            } else {
                s32 abs_y;

                s32 abs_x;
                actor->creature.target = scan_actor_along_heading(actor,
                                                                  sprite->tile_x,
                                                                  sprite->tile_y,
                                                                  actor->creature.facing, SPELL_CAST_SCAN_TILES);
                abs_x = abs(actor->creature.target_tile_x);
                abs_y = abs(actor->creature.target_tile_y);
                actor->creature.target_tile_x = abs_x;
                actor->creature.target_tile_y = abs_y;
            }

            if (create_actor_spell_effect(actor, ability, combined_cast,
                                          &body->action_state_flags) == NULL) {
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_u_boat_turn;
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
        body->action_timer++;
        if (body->action_timer == 3) {
            ObjectNodeHeader *effect;

            effect = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            if (effect != NULL) {
                UBoatSpellEffectBody *effect_state;
                SpriteFrameState *effect_sprite;
                ObjectPosition *effect_pos;
                s32 direction_index;

                effect_state = NODE_BODY(effect);
                effect_state->ticks_remaining = 16;
                effect->update_callback = update_facing_and_spawn_sprite_on_expiry;
                effect_state->reference_position = position;
                effect_state->direction_index = actor->creature.facing;
                effect_sprite = effect->sprite;
                *effect_sprite = *sprite;
                effect_sprite->scale_x = effect_sprite->scale_y = ONE;
                effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b =
                    COLOR_NEUTRAL_LEVEL;
                register_node(effect, project_sprite_chain);

                SELECT_VIEW_FRAMES(effect_sprite, uboat_spell_effect_direction_frames, actor->creature.facing);
                effect_sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

                direction_index = VIEW_DIRECTION(body->creature.facing);
                effect_sprite->depth_bias = -(view_direction_depth_biases[direction_index] * 4);
                effect_state->direction_index =
                    FACING_DIRECTION(body->creature.facing);
                effect_state->facing_angle = body->creature.facing;

                effect_pos = effect->position;
                effect_pos->x.w.i = position->x.w.i;
                effect_pos->y.w.i = position->y.w.i;
                effect_pos->z.w.i = position->z.w.i;
            }
        }

        if (body->action_timer == 16) {
            sprite->frameTable = uboat_direction_frames;
            select_sprite_entry(sprite, uboat_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                U_BOAT_SPELL_RESUME_FRAME);
            if (body->tail.scratch.u_boat.sprite_copy_count == 0) {
                create_owner_linked_directional_object(body, position, sprite);
            }
        }

        if (body->action_timer == 19 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            play_sound_if_enabled(AUDIO_U_BOAT_RELEASE);
        }

        if (body->action_timer < 25 &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_phase++;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (g_dungeon_status.active_actor == NULL) {
            body->action_timer = 0;
        }
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_u_boat_turn;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    }
}
