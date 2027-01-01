#include "frontend/settings.h"
#include "frontend/settings/owner_linked_body.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Mark the sprite for removal when the settings screen signals exit with bit 15. */
void remove_record_with_marked_owner(SettingsOwnerLinkedBody *body, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite) {
    if ((s16)body->owner->flags & SETTINGS_CLOSE_CHILDREN) {
        NODE_MARK_REMOVE(body);
    }
}
