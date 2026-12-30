#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/dreamin.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Runs Dreamin's attack: strikes after ten frames (at once off screen), then spends 1 MP and returns to its action
 * dispatch. */
void update_dreamin_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_QUICK_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_QUICK_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, dreamin_attack_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer != 10) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase++;
        return;

    case ACTOR_QUICK_ATTACK_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = update_dreamin_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

        return;
    }
}
