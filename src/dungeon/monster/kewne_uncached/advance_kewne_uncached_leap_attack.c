#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/kewne_uncached.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"


/* Updates action movement and directional animation through three states. */
void advance_kewne_uncached_leap_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 delta_x;
    s32 delta_y;
    s32 direction;
    u16 timer;
    u16 flags;

    switch (body->action_phase) {
    case ACTOR_QUICK_ATTACK_WIND_UP:
        flags = sprite->flags;
        if (flags & SPRITE_OFFSCREEN) {
            sprite->flags = flags | SPRITE_ANIM_DONE;
            body->action_phase = ACTOR_QUICK_ATTACK_FINISH;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        if ((flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        if (body->height_offset.parts.high != 0) {
            return;
        }
        sprite->frameTable = kewne_uncached_leap_attack_direction_frames;
        select_sprite_entry(sprite, kewne_uncached_leap_attack_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        body->action_timer = 0;
        play_sound_if_enabled(0x808);
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_STRIKE:
        timer = body->action_timer++;
        direction = FACING_DIRECTION(actor->facing);
        delta_x = -dir_step_x[direction] << 16;
        delta_y = -dir_step_y[direction] << 16;
        if (timer >= 3 && timer < 11) {
            motion->velocity_x.v -= delta_x;
            motion->velocity_y.v -= delta_y;
        } else if (body->action_timer < 18) {
            motion->velocity_x.v += delta_x;
            motion->velocity_y.v += delta_y;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        }
        if (sprite->frame_index == 5 && (sprite->flags & (SPRITE_ANIM_STEPPED | SPRITE_OFFSCREEN))) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        }
        if ((sprite->flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        sprite->frameTable = kewne_uncached_turn_direction_frames;
        select_sprite_entry(sprite, kewne_uncached_turn_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_FINISH:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dispatch_kewne_uncached_actions;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}
