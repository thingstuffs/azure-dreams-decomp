#include "town/person/state.h"
#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Decrement the object's countdown when its update returns zero and handle expiration. */
void tick_countdown_and_handle_expiration(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite, s32 update_arg) {
    if (select_object_setup_path(object, position, sprite) == 0) {
        object->timer--;
        if ((s16)object->timer <= 0) {
            object->unk_90 = 0;
            func_800CDFF8(object, position, sprite);
        }
    }
}
