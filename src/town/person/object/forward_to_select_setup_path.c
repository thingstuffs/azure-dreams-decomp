#include "common.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Pass the object, position and sprite to select_object_setup_path and ignore the fourth argument. */
void forward_to_select_setup_path(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                  s32 value_3) {
    select_object_setup_path(object, position, sprite);
}
