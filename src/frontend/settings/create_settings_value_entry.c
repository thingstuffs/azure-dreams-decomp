#include "common.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "engine/scene.h"
#include "frontend/settings.h"
#include "main/data.h"

/* Creates a settings line panel with a copy of the given entry and the given update callback; does nothing if no node
 * is free. */
void create_settings_value_entry(void (*update)(MainTitleValueEntry *), const MainTitleValueEntry *template) {
    ObjectNodeHeader *record;
    MainTitleValueEntry *entry;

    record = allocate_flagged_object_node(NODE_PLAIN_SPRITE);
    if (record != 0) {
        entry = NODE_BODY(record);
        *entry = *template;
        record->update_callback = update;
        register_node(record, build_menu_line_tile_packets);
    }
}
