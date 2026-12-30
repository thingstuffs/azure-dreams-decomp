#include "common.h"
#include "dungeon/actor/state.h"
#include "shared/entity.h"
#include "dungeon/player/action_handlers_data.h"

/* Lets the player choose the target of an item, from the first phase. */
void begin_player_item_target_state(struct ActorRecord *body, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor) {
    body->action_id = PLAYER_STATE_ITEM_TARGET;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
}
