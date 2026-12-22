#include "common.h"
#include "engine/graphics.h"
#include "shared/town_object.h"
#include "engine/node.h"
#include "town/menu.h"
#include "town/menu/effect.h"
#include "shared/slus_callbacks.h"




/* Decrement the countdown and reset the record data and handler when it expires. */
void register_sprite_when_timer_expires(TownObjectRecord *object) {
    u16 countdown;

    countdown = ((u16)object->unk_90) - 1;
    object->unk_90 = countdown;
    if ((s16)countdown <= 0) {
        register_node_if_unregistered(object, project_sprite_chain);
        object->unk_90 = 0xA;
        object->state_callback = unregister_sprite_when_timer_expires;
    }
}
