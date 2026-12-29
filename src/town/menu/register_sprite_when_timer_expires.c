#include "common.h"
#include "engine/graphics.h"
#include "shared/town_object.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/menu/effect.h"
#include "shared/slus_callbacks.h"




/* Count down; at zero draw the sprite again and hand over to unregister_sprite_when_timer_expires for 10 ticks, so
 * that it blinks. */
void register_sprite_when_timer_expires(TownObjectRecord *object) {
    s16 countdown;

    countdown = object->work_90 - 1;
    object->work_90 = countdown;
    if (countdown <= 0) {
        register_node_if_unregistered(object, project_sprite_chain);
        object->work_90 = 0xA;
        object->state_callback = unregister_sprite_when_timer_expires;
    }
}
