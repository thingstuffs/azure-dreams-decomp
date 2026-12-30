#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"

struct SpriteFrameState;
#include "common.h"
#include "dungeon/monster/cyclone.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Cyclone backs up and lunges to strike, or strikes at once offscreen, then spends MP and returns to its action
 * dispatch. */
void advance_cyclone_lunge_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        body->tail.scratch.cyclone.timer = 6;
        motion->velocity_x.v =
            -(((rcos(actor->creature.facing) >> 4) << 13) /
              body->tail.scratch.cyclone.timer);
        motion->velocity_y.v =
            -(((rsin(actor->creature.facing) >> 4) << 13) /
              body->tail.scratch.cyclone.timer);
        body->action_phase++;

    /* fallthrough */
    case ACTOR_STAGED_ATTACK_START:
        if (animation->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
            animation->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, animation, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer < 0) {
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
        }

        if (animation->flags & SPRITE_ANIM_DONE) {
            u8 *direction_anims = cyclone_attack_frames;

            SELECT_VIEW_FRAMES(animation, direction_anims, actor->creature.facing);
            body->tail.scratch.cyclone.timer = 6;
            motion->velocity_x.v =
                ((rcos(actor->creature.facing) >> 4) << 14) /
                body->tail.scratch.cyclone.timer;
            motion->velocity_y.v =
                ((rsin(actor->creature.facing) >> 4) << 14) /
                body->tail.scratch.cyclone.timer;
            body->tail.scratch.cyclone.timer--;
            create_directional_effect(body, motion, animation);
            create_offset_directional_effect(body, motion, animation);
            play_sound_if_enabled(AUDIO_MONSTER_LUNGE);
            body->action_phase++;
            body->action_timer = 0;
        }
        return;

    case ACTOR_STAGED_ATTACK_STRIKE:
        body->tail.scratch.cyclone.timer--;
        if (body->tail.scratch.cyclone.timer < 0) {
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
        }

        body->action_timer++;
        if ((body->action_timer == 5) || (animation->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, animation, actor->creature.facing, ATTACK_ADJACENT_TILE);
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }

    /* fallthrough */
    case ACTOR_STAGED_ATTACK_FINISH:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(actor, MP_POINTS(1));
            set_record_integer_tile_center(motion, animation->tile_x, animation->tile_y);
            motion->velocity_x.v =
                motion->velocity_y.v =
                    motion->velocity_z.v = 0;
            body->action_callback.handler = dispatch_cyclone_actions;
            g_dungeon_status.active_actor = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            advance_status_timers(actor);
        }
    }
}
