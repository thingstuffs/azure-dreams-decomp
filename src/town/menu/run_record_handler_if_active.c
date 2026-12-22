#include "common.h"
#include "slus/imports.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/menu.h"

/* Call the record handler and update its data if the record remains active. */
void run_record_handler_if_active(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    void (*handler)(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    handler = object->state_callback;
    if (handler != 0) {
        handler(object, position, sprite);
        if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
}
