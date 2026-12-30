#include "common.h"
#include "shared/town_object.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/state.h"

/* Restore the second set of direction animations, install the script motion handler and clear the slot's active
 * flag. */
void reset_person_animation_and_script_handler(TownObjectRecord *object, ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[1]);
    install_object_handler_and_clear_slot_flag(object, position, sprite);
}
