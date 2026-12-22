#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"


/* Sets object state bytes from the mode and clears its state word. */
void begin_deferred_player_item_effect(void *object_in, ObjectPosition *unused_position, struct SpriteFrameState *unused_2, ActorRecord *actor) {
    ActorRecord *object = object_in;
    object->action_id = 0x2B;
    if (actor == 0) {
        object->action_phase = 0x10;
    } else {
        object->action_phase = 0;
    }
    object->unk_8C.handler = 0;
    return;
}
