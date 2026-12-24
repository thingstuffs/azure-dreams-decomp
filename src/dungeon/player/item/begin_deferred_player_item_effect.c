#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"
#include "dungeon/player/action_handlers_data.h"


/* Sets the action to PLAYER_STATE_ITEM_EFFECT. Without an actor the player only holds after the effect. */
void begin_deferred_player_item_effect(void *object_in, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *actor) {
    ActorRecord *object = object_in;
    object->action_id = PLAYER_STATE_ITEM_EFFECT;
    if (actor == 0) {
        object->action_phase = PLAYER_ITEM_EFFECT_RUN_AND_HOLD;
    } else {
        object->action_phase = PLAYER_ITEM_EFFECT_RUN;
    }
    object->action_callback.handler = 0;
}
