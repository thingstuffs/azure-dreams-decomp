#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object.h"
#include "dungeon/actor/object.h"

/* When the countdown runs out, restore the person's animation table, select the directional animation and install
 * the script handler. */
void install_object_handler_after_countdown(TownObjectRecord *object, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        set_record_data_pointer(object);
        reset_person_animation_and_script_handler(object, position, sprite);
    }
}
