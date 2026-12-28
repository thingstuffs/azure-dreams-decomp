#include "dungeon/actor/animation.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/action_handlers_data.h"

/* Put the player turned into a frog into the sleeping state and clear the paralysis flag. */
void begin_player_frog_sleep(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *context) {
    entity->action_id = PLAYER_STATE_FROG_ASLEEP;
    entity->action_phase = 0;
    entity->action_callback.handler = 0;
    entity->action_timer = 0;
    context->creature.state_flags &= ~ACTOR_PARALYZED;
}
