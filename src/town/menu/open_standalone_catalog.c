#include "shared/object_node.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "town/menu/catalog.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "sdk/libgte.h"
#include "town/menu.h"
#include "slus.h"
#include "slus/animation_tick_data.h"
#include "town/menu/state.h"



/* Creates and starts the catalog; if its display nodes cannot be set up, releases them and marks the object for
 * removal. */
void open_standalone_catalog(void) {
    CatalogDisplay *obj_data;
    s32 global_flags;
    u16 object_flags;
    ObjectNodeHeader *obj;

    obj = allocate_flagged_object_node(0);
    if (obj != NULL) {
        obj_data = NODE_BODY(obj);
        if (initialize_catalog_display_nodes(obj_data) != 0) {
            animation_tick_scale = 1;
            initialize_catalog_glyph_cache();
            obj->sprite = &obj_data->links;
            initialize_catalog_state(obj_data);
            register_node(obj, draw_tinted_node_sprites_scratch);
            obj->update_callback = update_catalog;
            g_game_work.view.projection_distance = 0x200;
            SetGeomScreen(0x200);
            SetGeomOffset(0xA0, 0x78);
            SD_Call(0x701);
            return;
        }
        release_null_terminated_entries(obj_data->allocations);
        global_flags = object_flag_block.flags;
        object_flags = obj->flags;
        obj->flags = object_flags | NODE_REMOVE;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
    }
}
