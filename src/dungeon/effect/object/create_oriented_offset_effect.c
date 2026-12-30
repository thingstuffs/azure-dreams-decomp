#include "common.h"
#include "dungeon/effect/object.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"

#include "engine/node/allocation.h"

/* If a trail source is supplied, try to attach a trail emitter to the owner for the given frame count. */
void create_oriented_offset_effect(ObjectNodeHeader *owner, struct SpritePartCommand *trail_source, s16 frames_left) {
    ObjectNodeHeader *allocatedObject;
    PayloadObjectBody *body;

    if (trail_source != NULL) {
        allocatedObject = alloc_list_node(NODE_POSITION | NODE_EVICTABLE, &owner->next);
        if (allocatedObject != NULL) {
            allocatedObject->update_callback = &follow_sprite_point_and_emit_trail;
            body = NODE_BODY(allocatedObject);
            body->owner = owner;
            body->trail_source = trail_source;
            body->frames_left = frames_left;
        }
    }
}
