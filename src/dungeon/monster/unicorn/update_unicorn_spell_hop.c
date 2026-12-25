#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/unicorn.h"
#include "shared/object_node.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"





/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum UnicornSpellPhase {
    UNICORN_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    UNICORN_SPELL_WIND_UP = 1, /* play the first frames, then jump off; off screen go to WAIT_CD */
    UNICORN_SPELL_RISE = 2, /* rise for eight ticks */
    UNICORN_SPELL_WAIT_CD = 3, /* wait until the CD queue is empty */
    UNICORN_SPELL_RELEASE = 4, /* let the spell go at frame 1 and play the frames */
    UNICORN_SPELL_RECOVER = 5, /* play the last frames */
    UNICORN_SPELL_FINISH = 0xFF, /* wait until the spell has ended, then end the pose and give control back */
};

/* Updates the actor's move, animation, and recovery state. */
/* Animates Unicorn's vertical hop while casting a targeted spell with two effect rows, then restores idle
 * and status. */
void update_unicorn_spell_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 *move_id;
    s32 state;
    s16 use_player;
    s32 move_kind;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    SVECTOR position;

    state = body->action_phase;
    use_player = 0;
    switch (state) {
    case UNICORN_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            move_kind = (actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1;
            switch (move_kind) {
            case TURN_ACTION_COMBINED_3 - 1:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3 - 1:
                move_id = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2 - 1:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2 - 1:
                move_id = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1 - 1:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1 - 1:
                move_id = &actor->abilities[0].id;
                break;
            default:
                move_id = 0;
                break;
            }
        } else {
            move_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (move_kind) {
            case TURN_ACTION_ABILITY_3:
                move_id = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                move_id = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                move_id = &actor->abilities[0].id;
                break;
            default:
                move_id = 0;
                break;
            }
        }
        if (*move_id != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (use_player != 0) {
                target = primary_actor_record;
                actor->target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else if (item_action_definitions[*move_id].kind == SPELL_AIM_TARGET) {
                target = actor->target;
                if (target != 0) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->target_tile_x = target_sprite->tile_x;
                    actor->target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->target =
                    scan_actor_along_heading(actor,
                                  sprite->tile_x,
                                  sprite->tile_y,
                                  actor->facing, SPELL_CAST_SCAN_TILES);
                actor->target_tile_x = abs(actor->target_tile_x);
                actor->target_tile_y = abs(actor->target_tile_y);
            }

            position.vx = motion->x.w.i;
            position.vy = motion->y.w.i;
            position.vz = motion->z.w.i;
            if (create_actor_spell_effect(actor, move_id, use_player,
                              &body->action_state_flags) == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            create_two_row_object_group(&position, (*move_id - 1) % 3);
            body->action_phase++;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case UNICORN_SPELL_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = UNICORN_SPELL_WAIT_CD;
            return;
        }
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_frame_set_1, actor->facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->action_timer = 8;
        motion->velocity_z.v = -0x100000;
        body->action_phase++;
        return;

    case UNICORN_SPELL_RISE:
        motion->velocity_z.v += 0x10000;
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_spell_cast_direction_frames, actor->facing);
        motion->velocity_z.v = 0;
        body->action_phase++;
        return;

    case UNICORN_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case UNICORN_SPELL_RELEASE:
        if (!(((sprite->frame_index == 1) &&
               (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            return;
        }
        body->action_timer = 3;
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_frame_set_1, actor->facing);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->flags1C |= ACTOR_GROUNDED;

        body->action_phase++;
        return;

    case UNICORN_SPELL_RECOVER:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_spell_recovery_direction_frames, actor->facing);
        body->action_phase = UNICORN_SPELL_FINISH;
        return;

    case UNICORN_SPELL_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != unicorn_frame_set) {
            SELECT_VIEW_FRAMES(sprite, unicorn_frame_set, actor->facing);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_monster_actions_without_special_wait_on_level_up;
        advance_status_timers(actor);
        if (actor->pending_turn_updates > 0) {
            actor->pending_turn_updates--;
        }
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    }
}
