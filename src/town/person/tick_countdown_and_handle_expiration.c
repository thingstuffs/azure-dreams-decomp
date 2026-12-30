#include "town/person/state.h"
#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Count down if select_object_setup_path returns zero. On expiry clear work_90 and call start_person_spinning_jump. */
void tick_countdown_and_handle_expiration(TownObjectRecord *object, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    if (select_object_setup_path(object, position, sprite) == 0) {
        object->timer--;
        if (object->timer <= 0) {
            object->work_90 = 0;
            start_person_spinning_jump(object, position, sprite);
        }
    }
}
