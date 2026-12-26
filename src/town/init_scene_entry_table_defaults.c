#include "common.h"
#include "town/scene/shop_header_data.h"
#include "sdk/memory.h"
#include "town.h"
#include "shared/town_dispatch_data.h"
#include "shared/item_ids.h"


/* Writes the goods record of the weapon shop: the header, two goods and the end mark. */
TownFlaggedSceneEntryTable *init_weapon_shop_goods(TownFlaggedSceneEntryTable *table) {
    memcpy(&table->entries[0], &weapon_shop_registered_scene_entries_default_header[0], sizeof(table->entries[0]));
    table->entries[1].kind = ITEM_KIND_SWORD;
    table->entries[1].subtype = ITEM_COPPER_SWORD;
    table->entries[1].flags = 0;
    table->entries[1].amount = 0;
    table->entries[2].subtype = ITEM_MEDICINAL_HERB;
    table->entries[2].kind = ITEM_KIND_HERB;
    table->entries[2].flags = 0;
    table->entries[2].amount = 0;
    table->entries[3].kind = ITEM_KIND_NONE;
    table->entries[3].subtype = 0;
    return table;
}
