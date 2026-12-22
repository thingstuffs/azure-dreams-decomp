#include "frontend/settings.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Remove this effect node once its owner is marked for removal. */
void remove_effect_with_marked_owner(ColorEffect *body) {
    if ((s16)body->owner->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(body);
    }
}
