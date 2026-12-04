#include "common.h"
#include "sdk/memory.h"
#include "town.h"
#include "shared/town_dispatch_data.h"

typedef struct {
    s32 value;
} __attribute__((packed)) PackedWord;

extern PackedWord weapon_shop_registered_scene_entries_default_header[3];

/* Initialize a record with the default header and field values. */
TownFlaggedSceneEntryTable *init_scene_entry_table_defaults(TownFlaggedSceneEntryTable *table) {
    memcpy(table->header, &weapon_shop_registered_scene_entries_default_header[0], sizeof(PackedWord));
    table->entries[0].kind = 15;
    table->entries[0].subtype = 2;
    table->entries[0].flags = 0;
    table->entries[0].amount = 0;
    table->entries[1].subtype = 1;
    table->entries[1].kind = 1;
    table->entries[1].flags = 0;
    table->entries[1].amount = 0;
    table->entries[2].kind = 0;
    table->entries[2].subtype = 0;
    return table;
}
