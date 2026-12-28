#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "town/event/state.h"
#include "engine/node.h"
#include "town/menu/object.h"

/* Creates a town effect that shows a copy of the source sprite for five ticks. */
void create_timed_effect_object(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *source_sprite) {
    TownObjectRecord *objectState;
    ObjectNodeHeader *createdObject;
    SpriteFrameState *objectData;

    createdObject = create_town_effect_object(NODE_HEADER(owner), position, retire_object_on_check_or_timeout, 0);
    objectState = NODE_BODY(createdObject);
    if (createdObject != NULL) {
        objectData = createdObject->sprite;
        objectData->source = source_sprite->source;
        objectData->flags = source_sprite->flags;
        register_node_if_unregistered(objectState, project_sprite_chain);
        objectState->timer = 5;
    }
}
