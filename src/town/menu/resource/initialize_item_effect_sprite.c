#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/town_object.h"
#include "engine/node.h"
#include "town/menu/indexed_effect_vectors_g00583.h"

#include "town/menu/position_callbacks_api.h"
#include "engine/menu.h"

/* Set up an item effect sprite that follows the object whose slot number is the variant. */
void init_item_effect_sprite(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *sprite) {
    NODE_HEADER(object)->update_callback = &follow_linked_position_or_retire;
    object->slot = object->variant;
    sprite->source = item_effect_descriptor;
    register_node_if_unregistered(object, project_sprite_chain);
}
