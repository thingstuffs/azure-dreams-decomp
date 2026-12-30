#include "common.h"
#include "dungeon/monster/pulunpa_frames.h"
#include "dungeon/monster/pulunpa.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Runs Pulunpa's attack: strikes at animation frame 6 (at once off screen), then spends 1 MP and returns to its
 * action dispatch. */
void update_pulunpa_quick_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    u8 *direction_table;
    switch (body->action_phase) {
    case ACTOR_QUICK_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_QUICK_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        direction_table = pulunpa_attack_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_STRIKE:
        if (sprite->frame_index == 3 && (sprite->flags & SPRITE_ANIM_STEPPED)) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (!((sprite->frame_index == 6 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            return;
        }
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase++;
                        /* fallthrough */
    case ACTOR_QUICK_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dispatch_monster_actions_without_special;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        return;
    }
}
