#include "common.h"
#include "dungeon/actor/object.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"
#include "dungeon/item_view/name_editor_window.h"

/* Install release_entity_and_flag_removal as the object's update callback. */
void install_mode_gated_callback(ObjectNodeHeader *object) {
    object->update_callback = &release_entity_and_flag_removal;
}
