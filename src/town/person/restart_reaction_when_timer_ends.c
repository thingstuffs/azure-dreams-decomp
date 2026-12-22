#include "common.h"
#include "shared/town_object.h"




#include "town/person/object_setup.h"
#include "town/person.h"
/* Decrement the object countdown and call initialize_reaction_movement when it expires. */
void restart_reaction_when_timer_ends(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->timer--;
    if ((s16)object->timer <= 0) {
        initialize_reaction_movement(object, position, sprite);
    }
}
