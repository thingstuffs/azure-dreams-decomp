#include "common.h"
#include "engine/menu.h"
#include "shared/object_node.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "town/minigame/object.h"
#include "town/minigame/position.h"

/* The snowball panels copy their tile body before installing its fade or delay callback. */
void create_menu_line_object(TownCollectionPanelUpdate update, const SceneTileObject *template_tile) {
    ObjectNodeHeader *object;

    object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (object != 0) {
        SceneTileObject *panel = NODE_BODY(object);

        *panel = *template_tile;
        object->update_callback = update;
        register_node(object, build_menu_line_tile_packets);
    }
}
