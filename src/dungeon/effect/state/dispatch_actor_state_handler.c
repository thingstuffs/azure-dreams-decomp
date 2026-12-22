#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/effect/state.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/player.h"

/* Dispatch state handlers according to the signed state value and actor flags. */
void dispatch_actor_state_handler(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *object, ActorRecord *state) {
    s16 state_value;

    state_value = state->hp_delta;
    if ((state_value < 0) || (player->damage_reaction_flags & 1)) {
        object->flags = (u16) (object->flags & ~SPRITE_ANIM_PAUSED);
        begin_player_damage_reaction(player, position, object, state);
        return;
    }
    if (state_value > 0) {
        apply_pending_byte_increase(player, position, object, state);
    }
    if ((player->actor.action_id != 0xD) && (state->flags1C & ACTOR_ASLEEP)) {
        object->flags = (u16) (object->flags & ~SPRITE_ANIM_PAUSED);
        begin_player_sleep_action(player, position, object, state);
    }
}
