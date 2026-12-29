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
#include "shared/spell_ids.h"
#include "dungeon/effect.h"

enum {
    BARONG_TINT_DEFAULT = 0,
    BARONG_TINT_RED = 1,
    BARONG_TINT_BLUE = 2,
    BARONG_TINT_GREEN = 3
};

/* Casts Barong's spell with randomly colored particles, then recenters Barong and ends the turn once no actor is
 * active. */
void update_barong_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorAbility *ability;
    s16 combined_cast;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    s16 particle_count;
    void (*particle_update)(TimedEffectBody *, ObjectPosition *, SpriteFrameState *);
    enum { PARTICLE_DIM = 0x20, PARTICLE_BRIGHT = 0xE0 };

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

        if (ability->id != SPELL_NONE) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined_cast != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 spell_id;

                spell_id = ability->id;
                if (spell_definitions[spell_id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != 0) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 target_x;
                    s32 target_y;

                    actor->creature.target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    target_x = abs(actor->creature.target_tile_x);
                    target_y = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = target_x;
                    actor->creature.target_tile_y = target_y;
                }
            }

            if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0x11;

            SELECT_VIEW_FRAMES(sprite, barong_hold_direction_frames, actor->creature.facing);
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
            sprite->frameTable = barong_spell_direction_frames;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            select_sprite_entry(sprite, barong_spell_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        }
        if (body->action_timer < 2) {
            return;
        }

        particle_count = 0;
        particle_update = tick_effect_scale_ramp;
        for (; particle_count < 1; particle_count++) {
            s32 x_roll;
            s32 x_base;
            s32 y_roll;
            s32 y_base;
            s32 initial_color;
            TimedEffectBody *ramp;
            SpriteFrameState *particle_sprite;
            ObjectPosition *particle_position;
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
            particle_sprite->tpage_abr = BLEND_ADD;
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
            ramp->image_data = barong_spell_particle_sprite_source;
            particle_sprite->source = &ramp->image_data;

            color_choice = rand() & 3;
            if (color_choice == BARONG_TINT_DEFAULT) {
                continue;
            }
            particle_sprite->clut = color_choice + CLUT_ID(96, DUNGEON_EFFECT_CLUT_Y);
            particle_sprite->flags |= SPRITE_OWN_CLUT;
            switch (color_choice) {
            case BARONG_TINT_RED:
                particle_sprite->color.c.r = PARTICLE_BRIGHT;
                particle_sprite->color.c.g = particle_sprite->color.c.b = PARTICLE_DIM;
                break;
            case BARONG_TINT_BLUE:
                particle_sprite->color.c.b = PARTICLE_BRIGHT;
                particle_sprite->color.c.r = PARTICLE_DIM;
                particle_sprite->color.c.g = PARTICLE_DIM;
                break;
            case BARONG_TINT_GREEN:
                particle_sprite->color.c.g = PARTICLE_BRIGHT;
                particle_sprite->color.c.r = particle_sprite->color.c.b = PARTICLE_DIM;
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
                SELECT_VIEW_FRAMES(sprite, barong_direction_frames, actor->creature.facing);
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
