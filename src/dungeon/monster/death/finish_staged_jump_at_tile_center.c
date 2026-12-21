#include "common.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/actor_status_flags_g00165.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"


/* Updates a staged jump animation and returns the actor to its tile center. */
void finish_staged_jump_at_tile_center(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 state;
    u16 timer;
    u16 timer_3;
    s32 target_x_2;
    s32 current_x_2;
    s32 target_y_2;
    s32 current_y_2;
    s16 timer_2;

    state = action->action_phase;
    switch (state) {

    case 0:
        if (sprite->flags & 0x8000) {
            action->action_phase = 5;
            action->action_timer = 0;
            sprite->flags |= 0x6000;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        if (action->unk_A4.value != 0) {
            return;
        }
        sprite->frameTable = death_leap_windup_direction_frames;
        select_sprite_entry(sprite,
            death_leap_windup_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        action->action_timer = 8;
        action->action_phase++;
        return;

    case 1:
        timer = action->action_timer;

        action->action_timer = timer - 1;
        if ((s16)timer > 0 && !(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = death_frame_set_4;
        select_sprite_entry(sprite,
            death_frame_set_4[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        play_sound_if_enabled(0x707);
        action->action_timer = 6;
        action->tail.scratch.death.velocity = 0x80000;
        action->tail.scratch.death.acceleration = -0x20000;
        action->action_phase++;
        motion->velocity_x.v =
            -dir_step_x[(actor->facing >> 9) & 7] << 18;
        motion->velocity_y.v =
            -dir_step_y[(actor->facing >> 9) & 7] << 18;
        return;

    case 2:
        action->unk_A4.value += action->tail.scratch.death.velocity;
        action->tail.scratch.death.velocity += action->tail.scratch.death.acceleration;
        if (action->action_timer < 2) {
            motion->velocity_x.v =
                dir_step_x[(actor->facing >> 9) & 7] << 19;
            motion->velocity_y.v =
                dir_step_y[(actor->facing >> 9) & 7] << 19;
        }
        timer_3 = action->action_timer;

        action->action_timer = timer_3 - 1;
        if ((s16)timer_3 > 0 && !(sprite->flags & 0xE000)) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        action->action_phase++;
        play_sound_if_enabled(0x804);
        return;

    case 3:
        action->unk_A4.value += action->tail.scratch.death.velocity;
        action->tail.scratch.death.velocity += action->tail.scratch.death.acceleration;
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = death_frame_set_5;
        select_sprite_entry(sprite,
            death_frame_set_5[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        action->action_phase++;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        action->unk_A4.value = 0;
        return;

    case 4:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = death_frame_set_6;
        select_sprite_entry(sprite,
            death_frame_set_6[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        action->action_timer = 4;
        action->unk_A4.value = 0;
        action->action_phase++;
        target_x_2 = sprite->tile_x << 6;
        current_x_2 = motion->x.w.i - 0x20;

        motion->velocity_x.v = ((target_x_2 - current_x_2) << 16)
        / action->action_timer;
        target_y_2 = sprite->tile_y << 6;
        current_y_2 = motion->y.w.i - 0x20;

        motion->velocity_y.v = ((target_y_2 - current_y_2) << 16)
        / action->action_timer;
        return;

    case 5:
        timer_2 = (action->action_timer);

        if (timer_2 != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - 0x20;

            motion->velocity_x.v = ((target_x - current_x) << 16) / timer_2;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - 0x20;

            motion->velocity_y.v = ((target_y - current_y) << 16)
            / action->action_timer;
        }
        action->action_timer--;
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        spend_actor_mp(actor, 0x100);
        action->unk_8C.handler = death_action_resume_address;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        motion->x.w.i = (sprite->tile_x << 6) + 0x20;
        motion->y.w.i = (sprite->tile_y << 6) + 0x20;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}
