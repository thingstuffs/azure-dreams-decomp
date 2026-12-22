#include "dungeon/actor/animation.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/action_handlers_data.h"

/* Reset the entity to PLAYER_STATE_FROG_ASLEEP and clear its context's 0x20 flag. */
void finish_paralyzed_actor_action(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *context) {
    entity->action_id = PLAYER_STATE_FROG_ASLEEP;
    entity->action_phase = 0;
    entity->action_callback.handler = 0;
    entity->action_timer = 0;
    context->flags1C &= ~ACTOR_PARALYZED;
}
