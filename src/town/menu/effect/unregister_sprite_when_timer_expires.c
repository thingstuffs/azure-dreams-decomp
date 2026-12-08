#include "common.h"
#include "engine/node/registration.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/menu.h"
#include "town/menu/effect.h"

/* extern */

/* Decrement the countdown and reset it to ten while changing the handler when it expires. */
void unregister_sprite_when_timer_expires(TownObjectRecord *object, s32 value) {
    u16 remaining_ticks;

    remaining_ticks = object->unk_90 - 1;
    object->unk_90 = remaining_ticks;
    if ((remaining_ticks << 0x10) <= 0) {
        unlink_node_if_registered(object);
        object->unk_90 = 0xAU;
        object->state_callback.as_pm = register_sprite_when_timer_expires;
    }
}
