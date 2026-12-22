#include "common.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne_uncached.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"



/* Updates jump movement, animation, and landing across five states. */
/* Animates Kewne's backward windup and arcing strike, applies damage at tick 10, then returns to its tile
 * and spends MP. */
void update_jump_movement_and_landing(ActorRecord *jump, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u32 step_x;
    s32 step_y;
    u8 state;
    s16 *x_table;
    s16 *y_table;
    s16 *x_entry;
    s16 *y_entry;
    s32 arc;
    s16 timer;
    s16 *x_table_2;
    s16 *y_table_2;
    s16 *x_entry_2;
    s16 *y_entry_2;
    s32 arc_2;
    s32 direction_x;
    s32 dir_offset;
    s16 timer_2;
    s32 velocity_x_2;
    s32 velocity_y_2;

    state = jump->action_phase;
    if ((u32)state >= 5) {
        return;
    }
    switch (state) {
    case 0:
        if (sprite->flags & 0x8000) {
            jump->action_phase = 4;
            sprite->flags |= 0x6000;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        motion->velocity_x.v -=
            dir_step_x[(actor->facing >> 9) & 7] << 14;
        motion->velocity_y.v -=
            dir_step_y[(actor->facing >> 9) & 7] << 14;
        jump->unk_A0.value += 0x60000;
        if (jump->unk_A0.parts.high >= 0x31) {
            jump->unk_A0.parts.high = 0x30;
        }
        if (!(sprite->flags & 0x6000)) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        if (jump->unk_A0.parts.high < 0x30) {
            return;
        }
        sprite->frameTable = kewne_uncached_trail_attack_leap_direction_frames;
        select_sprite_entry(sprite,
            kewne_uncached_trail_attack_leap_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        func_801753DC(NODE_HEADER(jump), &actor->facing);
        state = jump->action_phase;
        jump->action_timer = 0;
        jump->action_phase = state + 1;
        return;

    case 1:
        x_table = dir_step_x;
        y_entry = (s16 *)((actor->facing >> 8) & 0xE);
        x_entry = (s16 *)((s32)y_entry + (u8 *)x_table); /* BYTES: the integer sum keeps the addu operand order; table index spellings swap it (bytes-20261221-m28) */
        y_table = dir_step_y;
        y_entry = (s16 *)((s32)y_entry + (u8 *)y_table); /* BYTES: the integer sum keeps the addu operand order; table index spellings swap it (bytes-20261221-m29) */
        arc = *x_entry;
        y_entry = (s16 *)(*y_entry);
        step_x = arc << 16;
        step_y = (s32)y_entry << 16;
        motion->velocity_x.v += step_x;
        motion->velocity_y.v += step_y;
        arc = -rsin((jump->action_timer) * 170);
        jump->unk_A0.value = ((arc * 5) << 8) + 0x300000;
        timer = jump->action_timer + 1;
        jump->action_timer = timer;
        if (timer < 9) {
            return;
        }
        sprite->frameTable = kewne_uncached_trail_attack_strike_direction_frames;
        select_sprite_entry(sprite,
            kewne_uncached_trail_attack_strike_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        play_sound_if_enabled(0x808);
        state = jump->action_phase;
        jump->action_phase = state + 1;
        return;

    case 2:
        if (jump->action_timer == 10) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        }
        x_table_2 = dir_step_x;
        dir_offset = (actor->facing >> 9) & 7;
        x_entry_2 = &x_table_2[dir_offset];
        y_table_2 = dir_step_y;
        y_entry_2 = &y_table_2[dir_offset];
        direction_x = *x_entry_2;
        arc_2 = *y_entry_2;
        step_x = direction_x << 16;
        step_y = arc_2 << 16;
        motion->velocity_x.v += step_x;
        motion->velocity_y.v += step_y;
        arc_2 = -rsin((jump->action_timer) * 170);
        jump->unk_A0.value = ((arc_2 * 5) << 8) + 0x300000;
        timer_2 = jump->action_timer + 1;
        jump->action_timer = timer_2;
        if (timer_2 < 13) {
            return;
        }
        sprite->frameTable = kewne_uncached_trail_attack_recover_direction_frames;
        select_sprite_entry(sprite,
            kewne_uncached_trail_attack_recover_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);

        velocity_x_2 = -x_table_2[(actor->facing >> 9) & 7] << 18;
        velocity_x_2 += velocity_x_2 >> 2;
        motion->velocity_x.v = velocity_x_2;

        velocity_y_2 = -y_table_2[(actor->facing >> 9) & 7] << 18;
        velocity_y_2 += velocity_y_2 >> 2;
        motion->velocity_y.v = velocity_y_2;
        jump->tail.scratch.kewne_uncached.velocity_step_x = motion->velocity_x.v / 24;
        jump->tail.scratch.kewne_uncached.velocity_step_y = motion->velocity_y.v / 24;
        jump->action_timer = 12;
        jump->action_phase++;
        return;

    case 3:
        motion->velocity_x.v -= jump->tail.scratch.kewne_uncached.velocity_step_x;
        motion->velocity_y.v -= jump->tail.scratch.kewne_uncached.velocity_step_y;
        if (jump->unk_A0.parts.high > 0) {
            jump->unk_A0.parts.high -= 0x10;
        } else {
            jump->unk_A0.parts.high = 0;
        }
    case 4:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        jump->unk_8C.handler = dispatch_kewne_uncached_actions;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags &= 0x7FFF;
    }
}
