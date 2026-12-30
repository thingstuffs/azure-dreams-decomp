#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"
#include "dungeon/player/action_handlers_data.h"

/* Start eating at phase zero with no action callback. */
void begin_player_eating(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite,
                         ActorRecord *unused_actor) {
    body->action_id = PLAYER_STATE_EAT;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
}
