#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"
#include "dungeon/player/action_handlers_data.h"

/* Clear the actor's handler slot and phase and set its action to PLAYER_STATE_USE_ITEM, or to the next one when no actor is given. */
void begin_mode_selected_item_action(ActorRecord *body, ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite, ActorRecord *actor) {
    body->action_id = PLAYER_STATE_USE_ITEM;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    if (actor == NULL) {
        body->action_id++;
    }
}
