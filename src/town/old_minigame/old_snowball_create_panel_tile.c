#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/minigame/position.h"

/* Creates an object for the supplied panel, installs its update, and registers its draw callback. */
void old_snowball_create_panel_tile(TownCollectionPanelUpdate callback, const MenuLineBody *payload)
{
    ObjectNodeHeader *object = allocate_list_node_800374FC(NODE_PLAIN_SPRITE, &old_minigame_node_list);

    if (object != 0) {
        MenuLineBody *body = NODE_BODY(object);
        *body = *payload;
        object->update_callback = callback;
        register_node_8003BC18(object, build_menu_line_tile_packets_8005888C);
    }
}
