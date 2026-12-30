#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person.h"
/* Decrements the countdown, then calls start_diagonal_exit and clears the heading when it expires. */
void start_diagonal_exit_on_timeout(TownObjectRecord *object, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        start_diagonal_exit(object, position, sprite);
        object->heading = 0;
    }
}
