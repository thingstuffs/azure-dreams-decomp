#include "common.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "shared/actor_action_flags.h"




/* Updates movement, height, and animation through the action states. */
void advance_kewne_trail_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 x_direction;
    u32 step_x;
    s32 step_y;
    u8 state;
    s32 direction_offset;
    s32 arc;
    s16 *directions_x;
    s16 *directions_y;
    s16 *direction_x_ptr;
    s16 *direction_y_ptr;
    s32 y_direction_or_arc;
    s32 velocity_x;
    s32 velocity_y;

    state = body->action_phase;
    if (state >= 5) {
        return;
    }
    switch (state) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = 4;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        motion->velocity_x.v -=
            dir_step_x[FACING_DIRECTION(actor->facing)] << 14;
        motion->velocity_y.v -=
            dir_step_y[FACING_DIRECTION(actor->facing)] << 14;
        body->action_work.height += 0x60000;
        if (body->action_work.parts.high >= 0x31) {
            body->action_work.parts.high = 0x30;
        }
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (body->action_work.parts.high < 0x30) {
            return;
        }
        sprite->frameTable = kewne_trail_attack_leap_direction_frames;
        select_sprite_entry(sprite,
            kewne_trail_attack_leap_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        create_three_trail_objects(NODE_HEADER(body), &actor->facing);
        body->action_timer = 0; body->action_phase++;
        return;

    case 1:
        direction_offset = (actor->facing >> 8) & 0xE;
        step_x = dir_step_x[direction_offset >> 1] << 16;
        step_y = dir_step_y[direction_offset >> 1] << 16;
        motion->velocity_x.v += step_x;
        motion->velocity_y.v += step_y;
        arc = -rsin(body->action_timer * 170);
        body->action_work.height = ((arc * 5) << 8) + 0x300000;
        body->action_timer++;
        if (body->action_timer < 9) {
            return;
        }
        sprite->frameTable = kewne_trail_attack_strike_direction_frames;
        select_sprite_entry(sprite,
            kewne_trail_attack_strike_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        play_sound_if_enabled(0x808);
        body->action_phase++;
        return;

    case 2:
        if (body->action_timer == 10) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        }
        directions_x = dir_step_x;
        direction_offset = FACING_DIRECTION(actor->facing);
        direction_x_ptr = &directions_x[direction_offset];
        directions_y = dir_step_y;
        direction_y_ptr = &directions_y[direction_offset];
        x_direction = *direction_x_ptr;
        y_direction_or_arc = *direction_y_ptr;
        step_x = x_direction << 16;
        step_y = y_direction_or_arc << 16;
        motion->velocity_x.v += step_x;
        motion->velocity_y.v += step_y;
        y_direction_or_arc = -rsin(body->action_timer * 170);
        body->action_work.height = ((y_direction_or_arc * 5) << 8) + 0x300000;
        body->action_timer++;
        if (body->action_timer < 13) {
            return;
        }
        sprite->frameTable = kewne_trail_attack_recover_direction_frames;
        select_sprite_entry(sprite,
            kewne_trail_attack_recover_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);

        velocity_x = -directions_x[FACING_DIRECTION(actor->facing)] << 18;
        velocity_x += velocity_x >> 2;
        motion->velocity_x.v = velocity_x;

        velocity_y = -directions_y[FACING_DIRECTION(actor->facing)] << 18;
        velocity_y += velocity_y >> 2;
        motion->velocity_y.v = velocity_y;
        body->tail.scratch.kewne.velocity_step_x = motion->velocity_x.v / 24;
        body->tail.scratch.kewne.velocity_step_y = motion->velocity_y.v / 24;
        body->action_timer = 12;
        body->action_phase++;
        return;

    case 3:
        motion->velocity_x.v -= body->tail.scratch.kewne.velocity_step_x;
        motion->velocity_y.v -= body->tail.scratch.kewne.velocity_step_y;
        if (body->action_work.parts.high > 0) {
            body->action_work.parts.high -= 0x10;
        } else {
            body->action_work.parts.high = 0;
        }
    /* fallthrough */
    case 4:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = kewne_action_resume_address;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        advance_status_timers(actor);
    }
}
