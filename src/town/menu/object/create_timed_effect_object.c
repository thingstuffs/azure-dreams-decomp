#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "town/event/state.h"
#include "engine/node.h"
#include "town/menu/object.h"

/* Create a town effect with the source sprite's image and flags. Its five-tick timer can be cut short by the removal
 * check. */
void create_timed_effect_object(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *source_sprite) {
    TownObjectRecord *objectState;
    ObjectNodeHeader *createdObject;
    SpriteFrameState *sprite;

    createdObject = create_town_effect_object(NODE_HEADER(owner), position, retire_object_on_check_or_timeout, NULL);
    objectState = NODE_BODY(createdObject);
    if (createdObject != NULL) {
        sprite = createdObject->sprite;
        sprite->source = source_sprite->source;
        sprite->flags = source_sprite->flags;
        register_node_if_unregistered(objectState, project_sprite_chain);
        objectState->timer = 5;
    }
}
