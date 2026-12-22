#include "common.h"
#include "dungeon/monster/nyuel.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"

/* Advance the action phases, updating movement and directional animation. */
void advance_nyuel_attack_lunge(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 move_ticks;
    u16 settle_ticks;

    switch (body->action_phase) {
    case 0:
        body->action_state_flags |= 8;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 5;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_x.v = (dir_step_x[(actor->facing >> 9) & 7] << 0x14);
        motion->velocity_y.v = (dir_step_y[(actor->facing >> 9) & 7] << 0x14);
        body->action_phase++;
        return;
    case 1:
        motion->velocity_x.v = ((s32) motion->velocity_x.v >> 1);
        motion->velocity_y.v = ((s32) motion->velocity_y.v >> 1);
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_9;
        select_sprite_entry(sprite, nyuel_frame_set_9[VIEW_DIRECTION(actor->facing)], 0);
        body->action_phase++;
        return;
    case 2:
        motion->velocity_x.v = ((s32) motion->velocity_x.v >> 1);
        motion->velocity_y.v = ((s32) motion->velocity_y.v >> 1);
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        play_sound_if_enabled(0x808);
        sprite->frameTable = nyuel_frame_set_10;
        select_sprite_entry(sprite, nyuel_frame_set_10[VIEW_DIRECTION(actor->facing)], 0);
        body->action_phase++;
        return;
    case 3:
        if (sprite->frame_index == 2) {
            if (sprite->flags & SPRITE_ANIM_STEPPED) {
                u16 move_duration;

                resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
                move_duration = 6;
                body->action_timer = move_duration;
                body->action_phase++;
                return;
            }
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_4;
        select_sprite_entry(sprite, nyuel_frame_set_4[VIEW_DIRECTION(actor->facing)], 0);
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        body->action_phase = 5;
        body->action_timer = 0;
        return;
    case 4:
        move_ticks = --body->action_timer;
        if ((s16) move_ticks > 0) {
            s32 target_x;
            s32 current_x;
            s32 target_coord_3;
            s32 current_coord_3;

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((target_x - current_x) << 0x10) / (s16) move_ticks;
            target_coord_3 = sprite->tile_y << 6;
            current_coord_3 = motion->y.w.i - 0x20;
            motion->velocity_y.v = ((target_coord_3 - current_coord_3) << 0x10) / body->action_timer;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_4;
        select_sprite_entry(sprite, nyuel_frame_set_4[VIEW_DIRECTION(actor->facing)], 0);
        body->action_phase++;
        return;
    case 5:
        settle_ticks = --body->action_timer;
        if ((s16) settle_ticks > 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((target_x - current_x) << 0x10) / (s16) settle_ticks;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - 0x20;
            motion->velocity_y.v = ((target_y - current_y) << 0x10) / body->action_timer;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_state_flags &= 0xFFF7;
        spend_actor_mp(actor, 0x100);
        body->action_callback.handler = update_nyuel_behavior;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        return;
    default:
        return;
    }
}
