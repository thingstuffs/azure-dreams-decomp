#include "frontend/settings.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Mark the effect for removal when the settings screen signals exit with bit 15. */
void remove_effect_with_marked_owner(ColorEffect *body) {
    if ((s16)body->owner->flags & SETTINGS_CLOSE_CHILDREN) {
        NODE_MARK_REMOVE(body);
    }
}
