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




/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum PicketSpellPhase {
    PICKET_SPELL_CAST = 0, /* start the spell and leap back, or end when the ability slot is empty */
    PICKET_SPELL_LEAP = 1, /* leap for two ticks; off screen let the spell go and go to FINISH */
    PICKET_SPELL_WAIT_CD = 2, /* wait until the CD queue is empty */
    PICKET_SPELL_RISE = 3, /* wait for frame 4, then let the spell go */
    PICKET_SPELL_FALL = 4, /* fall to the old height */
    PICKET_SPELL_SQUASH = 5, /* squash for four ticks */
    PICKET_SPELL_GLIDE_BACK = 6, /* glide back to the tile for ten ticks */
    PICKET_SPELL_FINISH = 16, /* wait until the spell has ended, then end the pose and give control back */
};

/* Updates the actor action sequence, including movement, landing, and recovery. */
/* Starts a targeted spell with two effect groups, animates a backward leap and landing squash, then
 * returns to its tile. */
void update_picket_spell_leap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 dir_offset;
    u16 angle;
    s16 *dir_x_table;
    s32 dir_x;
    s32 dir_y;
    u32 state;
    ActorAbility *ability;
    s32 special;
    u16 position[3];

    dir_x_table = dir_step_x;
    angle = actor->creature.facing;
    dir_offset = angle >> 8;
    dir_offset = (dir_offset & 0xE) >> 1;
    dir_x = dir_x_table[dir_offset];
    dir_y = dir_step_y[dir_offset];
    state = body->action_phase; body->action_timer--;
    special = 0;
    switch (state) {

    case PICKET_SPELL_CAST:
        body->tail.scratch.picket.launch_height = motion->z.w.i;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            u16 action_kind;

            action_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
            case TURN_ACTION_COMBINED_3:
                special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                special = 1;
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

        if (ability->id != 0) {
            ActorRecord *owner;
            u16 use_owner;
            SpriteFrameState *move_result;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            use_owner = special;
            if (use_owner) {
                owner = primary_actor_record;
                actor->creature.target = owner;
                move_result = NODE_HEADER(owner)->sprite;
                actor->creature.target_tile_x = move_result->tile_x;
                actor->creature.target_tile_y = move_result->tile_y;
            } else {
                dir_offset = ability->id;
                if (spell_definitions[dir_offset].aim == SPELL_AIM_TARGET) {
                    owner = actor->creature.target;
                    if (owner != 0) {
                        move_result = NODE_HEADER(owner)->sprite;
                        actor->creature.target_tile_x = move_result->tile_x;
                        actor->creature.target_tile_y = move_result->tile_y;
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

            {
                void *move_actor;

                move_actor = actor;
                position[0] = motion->x.w.i;
                position[1] = motion->y.w.i;
                position[2] = motion->z.w.i;
                move_result = create_actor_spell_effect(move_actor, ability, special,
                                            &body->action_state_flags);
            }
            if (!move_result) {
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
        {
            ActorRecord *owner;

            owner = primary_actor_record;
            g_dungeon_status.active_actor = 0;
            owner->action_data.halves.high--;
        }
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
        if (!((sprite->frame_index == 4 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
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
        if (!((actor->creature.state_flags & ACTOR_GROUNDED) && (motion->z.w.i <= body->tail.scratch.picket.launch_height))) {
            if (motion->z.w.i <= body->tail.scratch.picket.launch_height) {
                return;
            }
        }
        {
            u8 *effect;

            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            body->action_timer = 4;
            sprite->scale_x = ONE * 5 / 4;
            sprite->scale_y = ONE * 3 / 4;
            effect = picket_direction_frames;
            SELECT_VIEW_FRAMES(sprite, effect, actor->creature.facing);
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            body->action_phase++;
            return;
        }

    case PICKET_SPELL_SQUASH:
    {
        s32 ticks;
        s32 ticks_squared;

        ticks = body->action_timer;
        ticks_squared = ticks * ticks;
        ticks = 0x1000 + ticks_squared * 300;
        sprite->scale_x = ticks;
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
    {
        s32 current_coord;
        {
            s32 tile_coord;

            tile_coord = sprite->tile_x;
            current_coord = motion->x.w.i;
            tile_coord = tile_coord << TILE_SHIFT;
            current_coord -= TILE_SIZE / 2;
            motion->velocity_x.v =
                (tile_coord - current_coord) << 14;
        }
        {
            s32 tile_coord;
            s32 target_coord;

            tile_coord = sprite->tile_y;
            current_coord = motion->y.w.i;
            tile_coord <<= TILE_SHIFT;
            target_coord = tile_coord;
            current_coord -= TILE_SIZE / 2;
            motion->velocity_y.v =
                (target_coord - current_coord) << 14;
        }
    }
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
