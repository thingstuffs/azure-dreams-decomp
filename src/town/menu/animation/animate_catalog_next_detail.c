#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_parts.h"

/* Resets the object or updates entry values and words according to its state. */
void animate_catalog_next_detail(CatalogDisplay *obj)
{
    switch ((s16)(obj->transition_frame - 1)) {
    case 0:
        obj->parts.nodes[28]->handler = 0;
        reset_linked_value_records();
        refresh_catalog_secondary_detail(obj);
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(obj);
        break;

    case 7:
    case 8:
    case 9:
    {
        s32 entry_index;
        ItemMenuPart **entries;
        ItemMenuPart *entry;
        CatalogDisplayVector *inner;

        /* BYTES: local/global alloc priority: the loop note adds loop-weighted refs (REG_N_REFS) to a value; unwrap swaps callee-saved registers (ledger/onetrip_loadbearing.jsonl: town/func_8096DE1C). */
        do {
            entry_index = 14;
        } while (0);
        entries = catalog_display_node_slots;
        do {
            entry = entries[entry_index];
            inner = (CatalogDisplayVector *)entry->vector;
            inner->unsigned_halves.unk_02 += 0x100;
            entry_index++;
        } while (entry_index < 28);
        break;
    }

    case 10:
    {
        s32 entry_index;
        ItemMenuPart **entries;
        ItemMenuPart *entry;
        CatalogDisplayVector *inner;

        entry_index = 16;
        entries = catalog_display_node_slots;
        do {
            entries[entry_index]->handler = 0;
            entry_index++;
        } while (entry_index < 28);

        case 11:
        case 12:
        case 13:
        entry_index = 14;
        entries = catalog_display_node_slots;
        do {
            entry = entries[entry_index];
            inner = (CatalogDisplayVector *)entry->vector;
            inner->unsigned_halves.unk_02 += 0x100;
            entry_index++;
        } while (entry_index < 28);
        break;
    }

    case 14:
    {
        s32 entry_index;
        ItemMenuPart **entries;
        ItemMenuPart *entry;
        CatalogDisplayVector *inner;

        entry_index = 14;
        entries = catalog_display_node_slots;
        do {
            entry = entries[entry_index];
            inner = (CatalogDisplayVector *)entry->vector;
            inner->unsigned_halves.unk_02 += 0x100;
            entry_index++;
        } while (entry_index < 28);

        entry_index = 14;
        entries = catalog_display_node_slots;
        do {
            entries[entry_index]->handler = 0;
            entry_index++;
        } while (entry_index < 16);
        break;
    }

    case 19:
    default:
        break;
    }
}
