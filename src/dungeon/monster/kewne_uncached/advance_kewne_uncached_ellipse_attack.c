#include "dungeon/monster/kewne.h"
#include "common.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne_uncached.h"
#include "shared/actor_action_flags.h"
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

/* Kewne draws back, rises, dives and strikes, then recenters. Offscreen during the draw-back it strikes
 * immediately. The base cost is 1 MP. */
void update_kewne_uncached_ellipse_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor) {
    u32 direction_index;

    switch (body->action_phase) {

    case KEWNE_ELLIPSE_ATTACK_BEGIN:
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(AUDIO_MONSTER_LUNGE);
        }
        body->action_phase++;

    /* fallthrough */
    case KEWNE_ELLIPSE_ATTACK_DRAW_BACK:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = KEWNE_ELLIPSE_SKIP_WAIT;
            body->action_phase = KEWNE_ELLIPSE_ATTACK_FINISH;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        sprite->frame_ticks -= 2;
        direction_index = FACING_DIRECTION(actor->creature.facing);
        position->velocity_x.v -=
            dir_step_x[direction_index] << 16;
        position->velocity_y.v -=
            dir_step_y[direction_index] << 16;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            SELECT_VIEW_FRAMES(sprite, kewne_uncached_ellipse_attack_rise_direction_frames, actor->creature.facing);
            body->action_phase++;
        }

    /* fallthrough */
    case KEWNE_ELLIPSE_ATTACK_RISE:
        body->action_work.parts.high += 0x10;
        if (body->action_work.parts.high >= 0x31) {
            body->action_work.parts.high = 0x30;
            position->velocity_x.v = position->velocity_y.v = 0;
        }
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        if (body->action_work.parts.high < 0x30) {
            return;
        }

        body->action_timer = 0;
        if (body->action_phase == KEWNE_ELLIPSE_ATTACK_BEGIN) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        body->action_phase++;
        create_uncached_ellipse_ring_effect(NODE_HEADER(body), &actor->creature.facing,
                                            &body->action_phase);
        return;

    case KEWNE_ELLIPSE_ATTACK_DIVE: {
        short *direction_x = dir_step_x;
        short *direction_y = dir_step_y;

        position->velocity_x.v +=
            direction_x[FACING_DIRECTION(actor->creature.facing)] << 17;

        position->velocity_y.v +=
            direction_y[FACING_DIRECTION(actor->creature.facing)] << 17;

        body->action_work.height -= body->action_timer << 17;
        body->action_timer++;
        if (body->action_timer < 9) {
            return;
        }

        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        SELECT_VIEW_FRAMES(sprite, kewne_uncached_ellipse_attack_strike_direction_frames, actor->creature.facing);

        position->velocity_x.v =
            -direction_x[FACING_DIRECTION(actor->creature.facing)] << 20;

        position->velocity_y.v =
            -direction_y[FACING_DIRECTION(actor->creature.facing)] << 20;
        body->tail.scratch.kewne_uncached.velocity_step_x = position->velocity_x.v / 6;
        body->tail.scratch.kewne_uncached.velocity_step_y = position->velocity_y.v / 6;
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case KEWNE_ELLIPSE_ATTACK_GLIDE_BACK:
        position->velocity_x.v -= body->tail.scratch.kewne_uncached.velocity_step_x;
        position->velocity_y.v -= body->tail.scratch.kewne_uncached.velocity_step_y;
        body->action_work.height =
            rsin(body->action_timer * 146) * 160 + 0x100000;

    /* fallthrough */
    case KEWNE_ELLIPSE_ATTACK_FINISH:
        body->action_timer++;
        if (body->action_timer < 7 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_kewne_uncached_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        break;
    default:
        return;
    }
}
