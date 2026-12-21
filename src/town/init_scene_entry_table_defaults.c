#include "common.h"
#include "town/scene/shop_header_data.h"
#include "sdk/memory.h"
#include "town.h"
#include "shared/town_dispatch_data.h"


/* Initialize a record with the default header and field values. */
TownFlaggedSceneEntryTable *init_scene_entry_table_defaults(TownFlaggedSceneEntryTable *table) {
    memcpy(&table->entries[0], &weapon_shop_registered_scene_entries_default_header[0], sizeof(table->entries[0]));
    table->entries[1].kind = 15;
    table->entries[1].subtype = 2;
    table->entries[1].flags = 0;
    table->entries[1].amount = 0;
    table->entries[2].subtype = 1;
    table->entries[2].kind = 1;
    table->entries[2].flags = 0;
    table->entries[2].amount = 0;
    table->entries[3].kind = 0;
    table->entries[3].subtype = 0;
    return table;
}
