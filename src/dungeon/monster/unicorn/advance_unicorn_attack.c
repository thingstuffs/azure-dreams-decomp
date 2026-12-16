#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/unicorn/advance_unicorn_attack.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"

/* Advance the actor movement animation and settle it onto its destination tile. */
void advance_unicorn_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 direction_x;
    s32 direction_y;
    s32 direction_offset;
    s32 state;
    s32 next_state;
    s32 shifted_x;
    s32 shifted_y;
    s32 velocity_x_2;
    s32 velocity_y_2;
    s32 velocity_z_2;
    s32 tile_x_2;
    s32 position_x;
    s32 tile_y_2;
    s32 position_y;

    direction_offset = (actor->facing >> 8) & 0xE;
    direction_x = dir_step_x[direction_offset >> 1];
    direction_y = dir_step_y[direction_offset >> 1];
    body->action_timer--;
    state = body->action_phase;

    switch (state) {
    case 0:
        if (sprite->flags & 0x8000) {
            body->action_phase = 0xFF;
            sprite->flags |= 0x6000;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        (sprite->frameTable) = unicorn_attack_launch_direction_frames;
        select_sprite_entry(
            sprite,
            *(unicorn_attack_launch_direction_frames +
              (((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7)),
            0);
        shifted_x = direction_x << 19;
        motion->velocity_x.v = (direction_x << 17) - shifted_x;
        shifted_y = direction_y << 19;
        motion->velocity_y.v = (direction_y << 17) - shifted_y;
        body->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        body->action_timer = 4;
        motion->velocity_z.v = 0xFFFC0000;
        body->action_phase = body->action_phase + 1;
        return;

    case 1:
        body->height_offset.value += motion->velocity_z.v;
        motion->velocity_z.v += motion->velocity_z.v >> 2;
        if (body->action_timer > 0) {
            return;
        }

        (sprite->frameTable) = unicorn_attack_strike_direction_frames;
        select_sprite_entry(
            sprite,
            *(unicorn_attack_strike_direction_frames +
              (((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7)),
            0);
        next_state = body->action_phase;
        body->action_timer = 8;
        body->action_phase = next_state + 1;
        return;

    case 2:
        velocity_x_2 = motion->velocity_x.v;
        velocity_y_2 = motion->velocity_y.v;
        velocity_z_2 = motion->velocity_z.v;

        motion->velocity_x.v = velocity_x_2 - (velocity_x_2 >> 3);
        motion->velocity_y.v = velocity_y_2 - (velocity_y_2 >> 3);
        motion->velocity_z.v = velocity_z_2 - (velocity_z_2 >> 3);
        if (body->action_timer == 4) {
            motion->velocity_x.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_z.v = 0;
        }
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 4;
        motion->velocity_x.v = direction_x << 18;
        motion->velocity_y.v = direction_y << 18;
        play_sound_if_enabled(0x809);
        body->action_phase = body->action_phase + 1;
        return;

    case 3:
        body->height_offset.value += 0xC0000;
        motion->velocity_x.v += direction_x << 18;
        motion->velocity_y.v += direction_y << 18;
        if (body->action_timer > 0) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        body->action_phase = body->action_phase + 1;
        return;

    case 4:
        body->height_offset.value += 0xC0000;
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        (sprite->frameTable) = unicorn_attack_landing_direction_frames;
        select_sprite_entry(
            sprite,
            *(unicorn_attack_landing_direction_frames +
              (((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7)),
            0);
        motion->velocity_z.v = 0;
        body->height_offset.value = 0;
        body->action_state_flags &= 0xFFF7;
        actor->flags1C |= ACTOR_GROUNDED;
        body->action_phase = 0xFF;
        return;

    case 0xFF:
        tile_x_2 = sprite->tile_x << 6;
        position_x = motion->x.w.i - 0x20;
        motion->velocity_x.v = ((tile_x_2 - position_x) << 15) >> 1;
        tile_y_2 = sprite->tile_y << 6;
        position_y = motion->y.w.i - 0x20;
        motion->velocity_y.v = ((tile_y_2 - position_y) << 15) >> 1;
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        body->unk_8C.address = &unicorn_action_continuation_address;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= 0x7FFF;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

    }
}
