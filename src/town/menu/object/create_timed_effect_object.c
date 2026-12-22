#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "town/event/state.h"
#include "engine/node.h"
#include "town/menu/object.h"

struct IntVector3;

/* Creates an object, copies its source data fields, and initializes its state. */
void create_timed_effect_object(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *source_sprite) {
    TownObjectRecord *objectState;
    ObjectNodeHeader *createdObject;
    SpriteFrameState *objectData;

    createdObject = create_town_effect_object(NODE_HEADER(owner), (struct IntVector3 *)(position), retire_object_on_check_or_timeout, 0);
    objectState = NODE_BODY(createdObject);
    if (createdObject != NULL) {
        objectData = createdObject->sprite;
        objectData->source = source_sprite->source;
        objectData->flags = source_sprite->flags;
        register_node_if_unregistered(objectState, project_sprite_chain);
        objectState->timer = 5;
    }
}
