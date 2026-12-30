#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "town/menu/object.h"
#include "engine/node.h"

/* Decrement the counter and handle expiry or invoke the callback. */
void decrement_callback_object_timer(TownObjectRecord *self, ObjectPosition *unused_position) {
    TownStateHandler callback;

    self->timer--;
    if (self->timer <= 0) {
        unlink_node_if_registered(self);
        NODE_MARK_REMOVE(self);
        return;
    }

    callback = self->state_callback;
    if (callback != NULL) {
        callback(self);
    }
}
