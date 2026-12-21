#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"


/* Clear the actor's handler slot and phase and set its action to 0x2D when mode is zero, otherwise 0x2C. */
void begin_mode_selected_item_action(ActorRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *mode) {
    actor->action_id = 0x2C;
    actor->action_phase = 0;
    actor->unk_8C.handler = 0;
    if (mode == 0) {
        actor->action_id++;
    }
}
