#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "town/scene/object.h"
#include "town.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "town/shop.h"
#include "engine/node.h"


/* Install the item record for the found slot index into the object, then unlink it and set its local and global removal flags. */
void remove_object_with_item_data(TownObjectRecord *object, s32 item_index)
{
    install_slot_record_with_extra_data(item_index, &object->item);
    unlink_scene_list_node(object);
    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
}
