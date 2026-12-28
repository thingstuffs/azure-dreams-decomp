/* Wrappers that buy the selected entries of a list, or sell those after its header entry; furniture is left out. */
#include "town/scene/flagged_entry_followup_g00725.h"
#include "town/scene.h"
#include "shared/town_dispatch_data.h"
#include "town/shop/state.h"

/* Process the flagged entries in mode 0 (append them to the object list). */
void process_flagged_entries_mode_append(TownFlaggedSceneEntryTable *entries) {
    apply_shop_transaction(entries->entries, 0);
}

/* Process the flagged entries that follow the four-byte header, in mode 1. */
void process_flagged_entries_after_header(DungeonItemEntry *entries) {
    apply_shop_transaction(entries + 1, 1);
}
