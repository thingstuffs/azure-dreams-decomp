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
#include "shared/audio_commands.h"

/* Kewne lunges along the ground, strikes on frame 5 and returns to its tile before spending MP. Offscreen during
 * windup, it strikes immediately. */
void update_kewne_uncached_lunge_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    s32 delta_x;
    s32 delta_y;
    s32 direction;
    u16 timer;
    u16 sprite_flags;

    switch (body->action_phase) {
    case ACTOR_QUICK_ATTACK_WIND_UP:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            sprite->flags = sprite_flags | SPRITE_ANIM_DONE;
            body->action_phase = ACTOR_QUICK_ATTACK_FINISH;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        if ((sprite_flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        if (body->height_offset.parts.high != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kewne_uncached_lunge_attack_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_STRIKE:
        timer = body->action_timer++;
        direction = FACING_DIRECTION(actor->creature.facing);
        delta_x = -dir_step_x[direction] << 16;
        delta_y = -dir_step_y[direction] << 16;
        if (timer >= 3 && timer < 11) {
            position->velocity_x.v -= delta_x;
            position->velocity_y.v -= delta_y;
        } else if (body->action_timer < 18) {
            position->velocity_x.v += delta_x;
            position->velocity_y.v += delta_y;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        }
        if (sprite->frame_index == 5 && (sprite->flags & (SPRITE_ANIM_STEPPED | SPRITE_OFFSCREEN))) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        }
        if ((sprite->flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kewne_uncached_turn_direction_frames, actor->creature.facing);
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_FINISH:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_kewne_uncached_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}
