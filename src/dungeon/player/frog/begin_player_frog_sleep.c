#include "dungeon/actor/animation.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"

/* Put the player turned into a frog into the sleeping state and clear the paralysis flag. */
void begin_player_frog_sleep(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                             ActorRecord *actor) {
    body->action_id = PLAYER_STATE_FROG_ASLEEP;
    body->action_phase = PLAYER_SLEEP_BEGIN;
    body->action_callback.handler = NULL;
    body->action_timer = 0;
    actor->creature.state_flags &= ~ACTOR_PARALYZED;
}
