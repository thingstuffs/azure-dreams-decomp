#include "common.h"
#include "slus/imports.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/menu.h"

/* Run the object's state callback, then animate its sprite unless the callback marked the object for removal. */
void run_record_handler_if_active(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    void (*handler)(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    handler = object->state_callback;
    if (handler != NULL) {
        handler(object, position, sprite);
        if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
}
