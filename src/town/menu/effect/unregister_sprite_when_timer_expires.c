#include "common.h"
#include "engine/node/registration.h"
#include "shared/town_object.h"
#include "town/menu.h"
#include "town/menu/effect.h"
#include "engine/node.h"



/* Decrement the countdown and reset it to ten while changing the handler when it expires. */
void unregister_sprite_when_timer_expires(TownObjectRecord *object) {
    object->work_90--;
    if (object->work_90 <= 0) {
        unlink_node_if_registered(object);
        object->work_90 = 0xA;
        object->state_callback = register_sprite_when_timer_expires;
    }
}
