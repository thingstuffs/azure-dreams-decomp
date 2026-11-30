#include "common.h"
#include "dungeon/effect/object.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"

#include "engine/node/allocation.h"                  /* extern */

/* Allocate a trail updater when the owner has a sprite source. */
void create_oriented_offset_effect(ObjectNodeHeader *owner, struct SpritePartCommand *trail_source, s16 payloadShortValue) {
    ObjectNodeHeader *allocatedObject;
    PayloadObjectBody *objectData;

    if (trail_source != 0) {
        allocatedObject = allocate_list_node(0x210, &owner->next);
        if (allocatedObject != 0) {
            allocatedObject->update_callback = &update_oriented_offset_effect_position;
            objectData = NODE_BODY(allocatedObject);
            objectData->owner = owner;
            objectData->trail_source = trail_source;
            objectData->frames_left = payloadShortValue;
        }
    }
}
