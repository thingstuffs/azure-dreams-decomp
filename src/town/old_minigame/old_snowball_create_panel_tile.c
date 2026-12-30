#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/minigame/position.h"

/* Creates an object for the supplied panel, installs its update, and registers its draw callback. */
void old_snowball_create_panel_tile(TownCollectionPanelUpdate callback, const MenuLineBody *payload) {
    ObjectNodeHeader *object = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);

    if (object != NULL) {
        MenuLineBody *body = NODE_BODY(object);
        *body = *payload;
        object->update_callback = callback;
        old_minigame_register_node(object, old_minigame_build_menu_line_tile_packets);
    }
}
