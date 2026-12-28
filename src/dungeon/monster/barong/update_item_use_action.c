#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/monster/barong.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/monster/barong_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"

/* Updates an item-use action, its animation, and its particle effects. */
/* Starts a targeted spell, emits randomly colored particles during its animation, then restores movement
 * and status. */
void update_barong_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorAbility *ability;
    s16 is_special;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    s16 particle_count;
    void (*particle_update)(BarongScaleRampBody *, ObjectPosition *, SpriteFrameState *);
    s32 low_color;
    s32 high_color;

    is_special = 0;
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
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
            u8 *animations;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (is_special != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id;

                item_id = ability->id;
                if (spell_definitions[item_id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != 0) {
                        target_sprite = NODE_HEADER(target)->sprite;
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

            if (create_actor_spell_effect(actor, ability, is_special, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0x11;

            animations = barong_hold_direction_frames;
            SELECT_VIEW_FRAMES(sprite, animations, actor->creature.facing);
            body->action_phase++;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_barong_turn_action;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);

    /* fallthrough */
    case ACTOR_HELD_SPELL_RELEASE:
        body->action_timer--;
        if (body->action_timer <= 0 || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            body->action_phase++;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0xF;
        }
        if (body->action_timer == 8) {
            u8 *animations;
            s32 direction;

            animations = barong_spell_direction_frames;
            sprite->frameTable = animations;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            direction = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, animations[direction], 0);
        }
        if (body->action_timer < 2) {
            return;
        }

        particle_count = 0;
        particle_update = tick_effect_scale_ramp;
        low_color = 0x20;
        high_color = 0xE0;
        for (; particle_count < 1; particle_count++) {
            s32 x_roll;
            s32 x_base;
            s32 y_roll;
            s32 y_base;
            s32 initial_color;
            BarongScaleRampBody *ramp;
            SpriteFrameState *particle_sprite;
            ObjectPosition *particle_position;
            s32 color_roll;
            s16 color_choice;
            ObjectNodeHeader *particle;

            particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (particle == 0) {
                continue;
            }

            ramp = NODE_BODY(particle);
            ramp->ticks_left = 8;
            particle->update_callback = particle_update;
            register_node(particle, project_sprite_chain);
            particle_sprite = particle->sprite;
            particle_sprite->tpage_abr = low_color;
            particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            particle_position = particle->position;

            x_roll = rand();
            x_base = (u16)motion->x.w.i;
            x_base -= TILE_SIZE / 2;
            particle_position->x.w.i = x_base + (x_roll & 0x3F);

            y_roll = rand();
            y_base = (u16)motion->y.w.i;
            y_base -= TILE_SIZE / 2;
            particle_position->y.w.i = y_base + (y_roll & 0x3F);
            particle_position->z.w.i =
                motion->z.w.i - (rand() & 0x1F) - 0x30;

            particle_sprite = particle->sprite;

            particle_sprite->scale_x = particle_sprite->scale_y = ONE / 8;
            initial_color = COLOR_NEUTRAL_LEVEL;
            particle_sprite->color.c.r = particle_sprite->color.c.g = particle_sprite->color.c.b =
                initial_color;
            ramp->sprite_source = barong_spell_particle_sprite_source;
            particle_sprite->source = &ramp->sprite_source;

            color_roll = rand() & 3;
            color_choice = color_roll;
            if (color_choice == 0) {
                continue;
            }
            particle_sprite->clut = color_roll + CLUT_ID(96, 503);
            particle_sprite->flags |= SPRITE_OWN_CLUT;
            switch (color_choice) {
            case 1:
                particle_sprite->color.c.r = high_color;
                particle_sprite->color.c.g = particle_sprite->color.c.b = low_color;
                break;
            case 2:
                particle_sprite->color.c.b = high_color;
                particle_sprite->color.c.r = low_color;
                particle_sprite->color.c.g = low_color;
                break;
            case 3:
                particle_sprite->color.c.g = high_color;
                particle_sprite->color.c.r = particle_sprite->color.c.b = low_color;
                break;
            }
        }
        return;

    case ACTOR_HELD_SPELL_FINISH:
        {
            if (g_dungeon_status.active_actor == 0) {
                body->action_timer = 0;
            }
            body->action_timer--;
            if (body->action_timer <= 0) {
                body->action_timer = 0;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != barong_direction_frames) {
                u8 *animations;
                s32 direction;

                animations = barong_direction_frames;
                sprite->frameTable = animations;
                direction = VIEW_DIRECTION(actor->creature.facing);
                select_sprite_entry(sprite, animations[direction], 0);
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
            }
            if (g_dungeon_status.active_actor != 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_callback.handler = update_barong_turn_action;
            advance_status_timers(actor);
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.pending_turn_updates--;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        }

    }
}
