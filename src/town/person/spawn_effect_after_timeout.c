#include "town/person/effects.h"
#include "common.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "shared/vector.h"
#include "town/person.h"
#include "dungeon/actor/object.h"


/* Count down, then create a bouncing effect, load the timeout animations and start the next 21-tick countdown. */
void spawn_effect_after_timeout(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        create_bouncing_effect_object(position);
        set_direction_animations((object), sprite, timeout_effect_heading_entries);
        object->handler = install_object_handler_after_countdown;
        object->timer = 0x15;
    }
}
