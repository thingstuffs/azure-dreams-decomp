#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"
#include "dungeon/player/action_handlers_data.h"

/* Sets the action to PLAYER_STATE_ITEM_EFFECT. Without an actor the player only holds after the effect. */
void begin_deferred_player_item_effect(ActorRecord *body, ObjectPosition *unused_position,
                                       struct SpriteFrameState *unused_sprite, ActorRecord *actor) {
    ActorRecord *player_actor = body;
    player_actor->action_id = PLAYER_STATE_ITEM_EFFECT;
    if (actor == NULL) {
        player_actor->action_phase = PLAYER_ITEM_EFFECT_RUN_AND_HOLD;
    } else {
        player_actor->action_phase = PLAYER_ITEM_EFFECT_RUN;
    }
    player_actor->action_callback.handler = NULL;
}
