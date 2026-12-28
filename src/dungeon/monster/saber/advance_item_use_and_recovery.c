#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/item/actor_target.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/saber_action_frames.h"

#include "dungeon/monster/saber.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"


/* Advances item use, its visual effect, and the actor's recovery animation. */
/* Starts a targeted spell, creates an attached sprite effect and briefly changes the actor's palette, then
 * restores idle. */
void update_saber_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    SelectedItemActionEffectBody *effect_state;
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *effect_handle;
    s16 special_or_effect;
    SVECTOR effect_offset;
    ObjectNodeHeader *action_object;
    u8 state;
    ActorRecord *item_target;

    special_or_effect = 0;
    action_object = NODE_HEADER(body);
    state = body->action_phase;
    if (state > ACTOR_CHARGED_SPELL_FINISH) {
        return;
    }
    switch (state) {
    case ACTOR_CHARGED_SPELL_CAST: {
        ActorAbility *ability;

        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                special_or_effect = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                special_or_effect = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                special_or_effect = 1;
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
            if (special_or_effect != 0) {
                item_target = primary_actor_record;
                actor->creature.target = item_target;
                target_sprite = NODE_HEADER(item_target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id = ability->id;
                if (spell_definitions[item_id].aim == SPELL_AIM_TARGET) {
                    item_target = actor->creature.target;
                    if (item_target != 0) {
                        target_sprite = NODE_HEADER(item_target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    actor->creature.target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    dx = abs(actor->creature.target_tile_x);
                    dy = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = dx;
                    actor->creature.target_tile_y = dy;
                }
            }

            if (create_actor_spell_effect(actor, ability, special_or_effect, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0x11;
            body->action_phase++;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = saber_behavior_entry;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }

    case ACTOR_CHARGED_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);

    /* fallthrough */
    case ACTOR_CHARGED_SPELL_CHARGE:
        body->action_timer--;
        if (body->action_timer == 0xB || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            effect_handle = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            if (effect_handle != 0) {
                SpriteFrameState *actor_model;
                SpriteFrameState *item_sprite;
                ObjectPosition *item_position;
                u8 animation_id;

                effect_state = NODE_BODY(effect_handle);
                effect_state->ticks_remaining = 9;
                effect_handle->update_callback = update_timed_effect_depth_against_owner;
                effect_state->reference_position = motion;
                effect_state->facing = actor->creature.facing;
                item_sprite = effect_handle->sprite;
                *item_sprite = *sprite;
                item_sprite->scale_x = item_sprite->scale_y = ONE;
                item_sprite->color.c.r = item_sprite->color.c.g = item_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                register_node(effect_handle, project_sprite_chain);
                animation_id = saber_item_effect_frames[0];
                item_sprite->frameTable = saber_item_effect_frames;
                select_sprite_entry(item_sprite, animation_id, 0);
                item_sprite->tpage_abr = BLEND_ADD;
                item_sprite->clut = -CLUT_ROWS(2);
                item_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

                actor_model = action_object->sprite;
                item_position = effect_handle->position;
                if (get_sprite_attachment_offset(
                        actor_model->source, actor_model, &effect_offset, 1) != 0) {
                    item_position->x.w.i = motion->x.w.i;
                    item_position->y.w.i = motion->y.w.i;
                    item_position->z.w.i = motion->z.w.i;
                    item_position->x.w.i += effect_offset.vx;
                    item_position->y.w.i += effect_offset.vy;
                    item_position->z.w.i += effect_offset.vz;
                }
            }
        }

        if (body->action_timer == 0xB ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer == 0 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer <= 0 ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_phase++;
        }
        return;

    case ACTOR_CHARGED_SPELL_RELEASE:
        if ((sprite->frame_index == 3 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0x14;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            sprite->flags |= SPRITE_OWN_CLUT;
            body->tail.scratch.saber.saved_clut = sprite->clut;
            sprite->clut = CLUT_ID(0, 506);
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_CHARGED_SPELL_FINISH:
        {
            if (g_dungeon_status.active_actor == 0) {
                body->action_timer = 0;
            }
            body->action_timer--;
            if (body->action_timer <= 0) {
                body->action_timer = 0;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if (body->action_timer == 0x12) {
                sprite->flags &= ~SPRITE_OWN_CLUT;
                sprite->clut = body->tail.scratch.saber.saved_clut;
            }
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }

            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->flags &= ~SPRITE_OWN_CLUT;
            sprite->clut = body->tail.scratch.saber.saved_clut;

            if (sprite->frameTable != saber_direction_frames) {
                u8 *animations;

                animations = saber_direction_frames;
                SELECT_VIEW_FRAMES(sprite, animations, actor->creature.facing);
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if (g_dungeon_status.active_actor != 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_callback.handler = saber_behavior_entry;
            advance_status_timers(actor);
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.pending_turn_updates--;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        }
    }
}
