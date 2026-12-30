#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/effect/state.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/actor/state_ids.h"

/* Checks the player's HP change and sleep: starts the damage reaction, applies healing and starts the sleep action. */
void check_player_damage_and_sleep(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    s16 hp_delta;

    hp_delta = actor->creature.hp_delta;
    if ((hp_delta < 0) || (player->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE)) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        begin_player_damage_reaction(player, position, sprite, actor);
        return;
    }
    if (hp_delta > 0) {
        apply_pending_byte_increase(player, position, sprite, actor);
    }
    if ((player->actor.action_id != ACTOR_STATE_ASLEEP) && (actor->creature.state_flags & ACTOR_ASLEEP)) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        begin_player_sleep_action(player, position, sprite, actor);
    }
}
