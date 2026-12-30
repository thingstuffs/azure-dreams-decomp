#include "common.h"
#include "shared/direction.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "shared/actor_action_flags.h"

/* Kewne rises, leaps with three trails, strikes and glides back. Offscreen it strikes immediately and skips to the
 * finish. The base cost is 1 MP. */
void update_kewne_trail_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 x_direction;
    u32 step_x;
    s32 step_y;
    u8 state;
    s32 direction;
    s32 arc;
    s16 *directions_x;
    s16 *directions_y;
    s16 *direction_x_ptr;
    s16 *direction_y_ptr;
    s32 y_direction_or_arc;
    s32 velocity_x;
    s32 velocity_y;

    state = body->action_phase;
    if (state > KEWNE_TRAIL_ATTACK_FINISH) {
        return;
    }
    switch (state) {
    case KEWNE_TRAIL_ATTACK_RISE:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = KEWNE_TRAIL_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        position->velocity_x.v -=
            dir_step_x[FACING_DIRECTION(actor->creature.facing)] << 14;
        position->velocity_y.v -=
            dir_step_y[FACING_DIRECTION(actor->creature.facing)] << 14;
        body->action_work.height += 0x60000;
        if (body->action_work.parts.high >= 0x31) {
            body->action_work.parts.high = 0x30;
        }
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        if (body->action_work.parts.high < 0x30) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kewne_trail_attack_leap_direction_frames, actor->creature.facing);
        create_three_trail_objects(NODE_HEADER(body), &actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case KEWNE_TRAIL_ATTACK_LEAP:
        step_x = dir_step_x[FACING_DIRECTION(actor->creature.facing)] << 16;
        step_y = dir_step_y[FACING_DIRECTION(actor->creature.facing)] << 16;
        position->velocity_x.v += step_x;
        position->velocity_y.v += step_y;
        arc = -rsin(body->action_timer * (ANGLE_HALF_TURN / 12));
        body->action_work.height = ((arc * 5) << 8) + 0x300000;
        body->action_timer++;
        if (body->action_timer < 9) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kewne_trail_attack_strike_direction_frames, actor->creature.facing);
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        body->action_phase++;
        return;

    case KEWNE_TRAIL_ATTACK_STRIKE:
        if (body->action_timer == 10) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }
        directions_x = dir_step_x;
        direction = FACING_DIRECTION(actor->creature.facing);
        direction_x_ptr = &directions_x[direction];
        directions_y = dir_step_y;
        direction_y_ptr = &directions_y[direction];
        x_direction = *direction_x_ptr;
        y_direction_or_arc = *direction_y_ptr;
        step_x = x_direction << 16;
        step_y = y_direction_or_arc << 16;
        position->velocity_x.v += step_x;
        position->velocity_y.v += step_y;
        y_direction_or_arc = -rsin(body->action_timer * (ANGLE_HALF_TURN / 12));
        body->action_work.height = ((y_direction_or_arc * 5) << 8) + 0x300000;
        body->action_timer++;
        if (body->action_timer < 13) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kewne_trail_attack_recover_direction_frames, actor->creature.facing);

        velocity_x = -directions_x[FACING_DIRECTION(actor->creature.facing)] << 18;
        velocity_x += velocity_x >> 2;
        position->velocity_x.v = velocity_x;

        velocity_y = -directions_y[FACING_DIRECTION(actor->creature.facing)] << 18;
        velocity_y += velocity_y >> 2;
        position->velocity_y.v = velocity_y;
        body->tail.scratch.kewne.velocity_step_x = position->velocity_x.v / 24;
        body->tail.scratch.kewne.velocity_step_y = position->velocity_y.v / 24;
        body->action_timer = 12;
        body->action_phase++;
        return;

    case KEWNE_TRAIL_ATTACK_GLIDE_BACK:
        position->velocity_x.v -= body->tail.scratch.kewne.velocity_step_x;
        position->velocity_y.v -= body->tail.scratch.kewne.velocity_step_y;
        if (body->action_work.parts.high > 0) {
            body->action_work.parts.high -= 0x10;
        } else {
            body->action_work.parts.high = 0;
        }
    /* fallthrough */
    case KEWNE_TRAIL_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_kewne_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        advance_status_timers(actor);
    }
}
