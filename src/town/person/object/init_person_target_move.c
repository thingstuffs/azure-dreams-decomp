#include "town/person.h"
#include "town/person/object.h"


/* Start descriptor entry list 9, then start the person's move to its target. */
void init_person_target_move(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[9]);
    start_person_target_move(object, position, sprite);
}
