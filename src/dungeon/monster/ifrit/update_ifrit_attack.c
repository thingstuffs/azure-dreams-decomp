#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/monster/ifrit.h"
#include "shared/actor_action_flags.h"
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
#include "dungeon/player/object.h"
#include "dungeon/actor/state_ids.h"

/* Strike on entering frame 4 or immediately offscreen. Recenter Ifrit, pay a base cost of 1 MP and resume action
 * selection. */
void update_ifrit_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state;

    state = body->action_phase;
    body->action_timer--;
    switch (state) {
    case ACTOR_LONG_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_LONG_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        SELECT_VIEW_FRAMES(sprite, ifrit_attack_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_LONG_ATTACK_STRIKE:
        if (((sprite->frame_index == 4) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            play_sound_if_enabled(AUDIO_BARONG_IFRIT_ATTACK);
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_phase = ACTOR_LONG_ATTACK_FINISH;
        }
        return;

    case ACTOR_LONG_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_monster_actions_without_special;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;
    }
}
