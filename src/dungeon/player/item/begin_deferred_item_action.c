#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"
#include "dungeon/player/action_handlers_data.h"


/* Set the record's state to PLAYER_STATE_EAT and clear its associated fields. */
void begin_deferred_item_action(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *unused_actor) {
    body->action_id = PLAYER_STATE_EAT;
    body->action_phase = 0;
    body->action_callback.handler = 0;
}
