#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/picket.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"




/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum PicketSpellPhase {
    PICKET_SPELL_CAST = 0, /* start the spell and leap back, or end when the ability slot is empty */
    PICKET_SPELL_LEAP = 1, /* leap for two ticks; off screen let the spell go and go to FINISH */
    PICKET_SPELL_WAIT_CD = 2, /* wait until the CD queue is empty */
    PICKET_SPELL_RISE = 3, /* let the spell go at frame 4, at the end of the frames or off screen */
    PICKET_SPELL_FALL = 4, /* fall until on the ground or below the height it left from */
    PICKET_SPELL_SQUASH = 5, /* squash for four ticks */
    PICKET_SPELL_GLIDE_BACK = 6, /* glide back to the tile for ten ticks */
    PICKET_SPELL_FINISH = 16, /* end the pose, wait for the spell to end, then give control back */
};

/* The sprite frame that cues spell release for Picket. */
enum PicketSpellFrame {
    PICKET_SPELL_RELEASE_FRAME = 4, /* Release the spell and start moving forward during the leap */
};

/* Starts a targeted spell with two effect groups, animates a backward leap and landing squash, then
 * returns to its tile. */
void update_picket_spell_leap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 direction_or_spell;
    s32 dir_x;
    s32 dir_y;
    ActorAbility *ability;
    s16 combined_cast;
    u16 position[3];

    direction_or_spell = FACING_DIRECTION(actor->creature.facing);
    dir_x = dir_step_x[direction_or_spell];
    dir_y = dir_step_y[direction_or_spell];
    body->action_timer--;
    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {

    case PICKET_SPELL_CAST:
        body->tail.scratch.picket.launch_height = motion->z.w.i;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            u16 action_kind;

            action_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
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
            case TURN_ACTION_UNUSED:
            default:
                ability = 0;
            }
        } else {
            u16 action_kind;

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
            }
        }

        if (ability->id != SPELL_NONE) {
            ActorRecord *target;
            SpriteFrameState *target_sprite;
            ObjectNodeHeader *spell_effect;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined_cast) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                direction_or_spell = ability->id;
                if (spell_definitions[direction_or_spell].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != 0) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    actor->creature.target = scan_actor_along_heading(actor,
                        sprite->tile_x,
                        sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                    actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
                }
            }

            position[0] = motion->x.w.i;
            position[1] = motion->y.w.i;
            position[2] = motion->z.w.i;
            spell_effect = create_actor_spell_effect(actor, ability, combined_cast,
                                                    &body->action_state_flags);
            if (!spell_effect) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            create_two_effect_groups(motion, sprite, actor, 10);
            body->height_offset.value = 0;
            body->action_timer = 2;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            {
                s32 back_x;
                s32 back_y;

                back_x = -dir_x;
                back_y = -dir_y;
                motion->velocity_x.v =
                    (back_x << 18) + (back_x << 19);
                motion->velocity_y.v =
                    (back_y << 18) + (back_y << 19);
            }
            motion->velocity_z.v = WORLD_UNITS(-13);
            {
                body->action_phase++;
                return;
            }
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_picket_behavior;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case PICKET_SPELL_LEAP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = PICKET_SPELL_FINISH;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            return;
        }
        if (body->action_timer <= 0) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_z.v = 0;
            motion->velocity_x.v = dir_x << 18;
            motion->velocity_y.v = dir_y << 18;
            motion->velocity_z.v = WORLD_UNITS(-13);
            {
                body->action_phase++;
                return;
            }
        }
        motion->velocity_x.v *= 2;
        motion->velocity_y.v *= 2;
        return;

    case PICKET_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case PICKET_SPELL_RISE:
        motion->velocity_z.v += WORLD_UNITS(3);
        if (!((sprite->frame_index == PICKET_SPELL_RELEASE_FRAME && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            return;
        }
        {
            motion->velocity_x.v = dir_x << 19;
            motion->velocity_y.v = dir_y << 19;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            body->action_phase++;
            return;
        }

    case PICKET_SPELL_FALL:
        motion->velocity_z.v += WORLD_UNITS(2);
        if (((actor->creature.state_flags & ACTOR_GROUNDED) &&
             motion->z.w.i <= body->tail.scratch.picket.launch_height) ||
            motion->z.w.i > body->tail.scratch.picket.launch_height) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            body->action_timer = 4;
            sprite->scale_x = ONE * 5 / 4;
            sprite->scale_y = ONE * 3 / 4;
            SELECT_VIEW_FRAMES(sprite, picket_direction_frames, actor->creature.facing);
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            body->action_phase++;
        }
        return;

    case PICKET_SPELL_SQUASH:
    {
        s32 ticks_or_scale;
        s32 ticks_squared;

        ticks_or_scale = body->action_timer;
        ticks_squared = ticks_or_scale * ticks_or_scale;
        ticks_or_scale = ONE + ticks_squared * 300;
        sprite->scale_x = ticks_or_scale;
        sprite->scale_y = ONE - ticks_squared * 200;
    }
        if (body->action_timer > 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, picket_dash_direction_frames, actor->creature.facing);
        body->action_timer = 10;
        body->action_phase++;
        return;

    case PICKET_SPELL_GLIDE_BACK:
        motion->velocity_x.v = distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 14;
        motion->velocity_y.v = distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 14;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        sprite->flags |= SPRITE_ANIM_DONE;
        body->action_phase = PICKET_SPELL_FINISH;
        return;

    case PICKET_SPELL_FINISH:
    {

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != picket_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, picket_direction_frames, actor->creature.facing);
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = update_picket_behavior;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    }
    /* fallthrough */
    default:
        return;
    }
}
