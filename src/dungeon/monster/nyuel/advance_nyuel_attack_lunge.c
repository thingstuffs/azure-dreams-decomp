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
void advance_nyuel_attack_lunge(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 move_ticks;
    u16 settle_ticks;
    u8 phase;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        action->action_state_flags = (u16) (action->action_state_flags | 8);
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 5U;
            action->action_timer = 0U;
            sprite->flags = (u16) (sprite->flags
                | SPRITE_ANIM_DONE);
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_x.v = (dir_step_x[(actor->facing >> 9) & 7] << 0x14);
        motion->velocity_y.v = (dir_step_y[(actor->facing >> 9) & 7] << 0x14);
        action->action_phase++;
        return;
    case 1:
        motion->velocity_x.v = ((s32) motion->velocity_x.v >> 1);
        motion->velocity_y.v = ((s32) motion->velocity_y.v >> 1);
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_9;
        select_sprite_entry(sprite, nyuel_frame_set_9[VIEW_DIRECTION(actor->facing)], 0);
        action->action_phase++;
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
        action->action_phase++;
        return;
    case 3:
        if (sprite->frame_index == 2) {
            if (sprite->flags & SPRITE_ANIM_STEPPED) {
                u16 move_duration;

                resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
                move_duration = 6;
                action->action_timer = move_duration;
                action->action_phase++;
                return;
            }
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_4;
        select_sprite_entry(sprite, *(VIEW_DIRECTION(actor->facing)
            + nyuel_frame_set_4), 0);
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        action->action_phase = 5U;
        action->action_timer = 0;
        return;
    case 4:
        move_ticks = action->action_timer - 1;
        action->action_timer = move_ticks;
        if ((s16) move_ticks > 0) {
            s32 target_coord;
            s32 current_coord;
            s32 target_coord_3;
            s32 current_coord_3;

            target_coord = sprite->tile_x << 6;
            current_coord = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((target_coord - current_coord) << 0x10) / (s16) move_ticks;
            target_coord_3 = sprite->tile_y << 6;
            current_coord_3 = motion->y.w.i - 0x20;
            motion->velocity_y.v = ((target_coord_3 - current_coord_3) << 0x10) / action->action_timer;
        } else {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_4;
        select_sprite_entry(sprite, nyuel_frame_set_4[VIEW_DIRECTION(actor->facing)], 0);
        action->action_phase++;
        return;
    case 5:
        settle_ticks = action->action_timer - 1;
        action->action_timer = settle_ticks;
        if ((s16) settle_ticks > 0) {
            s32 target_coord;
            s32 current_coord;
            s32 target_coord_2;
            s32 current_coord_2;

            target_coord = sprite->tile_x << 6;
            current_coord = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((target_coord - current_coord) << 0x10) / (s16) settle_ticks;
            target_coord_2 = sprite->tile_y << 6;
            current_coord_2 = motion->y.w.i - 0x20;
            motion->velocity_y.v = ((target_coord_2 - current_coord_2) << 0x10) / action->action_timer;
        } else {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        action->action_state_flags = (u16) (action->action_state_flags & 0xFFF7);
        spend_actor_mp(actor, 0x100);
        action->unk_8C.handler = update_nyuel_behavior;
        g_dungeon_status.active_actor = 0;
        actor->action_flags = (u16) ((actor->action_flags) & ACTOR_ACTION_CLEAR_PENDING_MASK);
        advance_status_timers(actor);
        return;
    default:
        return;
    }
}
