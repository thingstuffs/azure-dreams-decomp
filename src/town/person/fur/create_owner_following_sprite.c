#include "shared/item_ids.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "engine/menu.h"
#include "town/person.h"
#include "town/person/position.h"
struct ObjectNodeHeader;

/* Create an octopus dumplings sprite linked to the owner and place it immediately. */
void *create_owner_following_sprite(TownObjectRecord *linked_object) {
    ObjectPosition *position;
    SpriteFrameState *sprite;
    TownObjectRecord *follower;
    ObjectNodeHeader *object;

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    follower = NODE_BODY(object);
    position = object->position;
    sprite = object->sprite;
    follower->parent = linked_object;
    object->update_callback = place_at_linked_object_offset;
    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.word = COLOR_NEUTRAL;
    sprite->source = lookup_item_category_mapped_value(ITEM_KIND_TOWN_ITEM, ITEM_OCTOPUS_DUMPLINGS);
    register_node(object, project_sprite_chain);
    object->update_callback(follower, position, sprite);
    return object;
}
