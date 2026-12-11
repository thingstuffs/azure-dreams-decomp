#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "town/menu/object.h"
#include "engine/node.h"

/* Decrement the counter and handle expiry or invoke the callback. */
void decrement_callback_object_timer(TownObjectRecord *self, ObjectPosition *expiry_arg)
{
    void (*callback)(TownObjectRecord *self);
    u16 counter;

    counter = (u16)self->timer - 1;
    self->timer = counter;
    if ((counter << 16) <= 0) {
        unlink_node_if_registered(self);
        NODE_HEADER(self)->flags =
            (u16)(NODE_HEADER(self)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    callback = (void (*)(TownObjectRecord *))self->state_callback.as_pm;
    if (callback != 0) {
        callback(self);
    }
}
