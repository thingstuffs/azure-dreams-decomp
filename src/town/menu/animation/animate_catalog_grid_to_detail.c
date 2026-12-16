#include "common.h"
#include "town/menu/catalog.h"
#include "records/Rec_func_801237A4_arg0.h"
#include "shared/object_payload.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/animation.h"

/* Updates or clears table entries according to the request code. */
void animate_catalog_grid_to_detail(CatalogDisplay *request)
{
    s32 action_index;
    s32 entry_index_4;
    ItemMenuPart **entry_slot_4;
    ItemMenuPart *entry_4;
    ItemMenuDisplayPosition *entry_data_3;
    u16 field_value_3;
    s32 entry_index_3;
    ItemMenuPart **entry_slot_3;
    ItemMenuPart *entry_3;
    ItemMenuDisplayPosition *entry_data_2;
    u16 field_value_2;
    s32 entry_index_2;
    ItemMenuPart **entry_slot_2;
    ItemMenuPart *entry_2;

    action_index = (s16)(request->transition_frame - 1);
    switch (action_index) {
    case 0:
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(request);
        return;
    case 7:
    case 8:
    case 9:
        entry_index_4 = 0x1C;
        entry_slot_4 = &catalog_display_node_slots[entry_index_4];
        do {
            entry_4 = *entry_slot_4;
            entry_data_3 = entry_4->vector;
            field_value_3 = entry_data_3->position.rotation_y;
            do {
                entry_index_4++;
            } while (0);
            field_value_3 += 0x100;
            entry_data_3->position.rotation_y = field_value_3;
            entry_slot_4 += 1;
        } while (entry_index_4 < 0x62);
        return;
    case 10:
    {
        s32 entry_index;
        ItemMenuPart **entry_slot;
        ItemMenuPart *entry;

        entry_index = 0x1E;
        entry_slot = &catalog_display_node_slots[entry_index];
        do {
            do {
                entry = *entry_slot;
            } while (0);
            entry_index++;
            entry->handler = 0;
            entry_slot += 1;
        } while (entry_index < 0x62);
    }
    case 11:
    case 12:
    case 13:
    {
        s32 entry_index;
        ItemMenuPart **entry_slot;
        ItemMenuPart *entry;
        ItemMenuDisplayPosition *entry_data;
        u16 field_value;

        entry_index = 0x1C;
        entry_slot = &catalog_display_node_slots[entry_index];
        do {
            entry = *entry_slot;
            entry_data = entry->vector;
            field_value = entry_data->position.rotation_y;
            do {
                entry_index++;
            } while (0);
            field_value += 0x100;
            entry_data->position.rotation_y = field_value;
            entry_slot += 1;
        } while (entry_index < 0x62);
    }
        break;
    case 14:
        entry_index_3 = 0x1C;
        entry_slot_3 = &catalog_display_node_slots[entry_index_3];
        do {
            entry_3 = *entry_slot_3;
            entry_data_2 = entry_3->vector;
            field_value_2 = entry_data_2->position.rotation_y;
            do {
                entry_index_3++;
            } while (0);
            field_value_2 += 0x100;
            entry_data_2->position.rotation_y = field_value_2;
            entry_slot_3 += 1;
        } while (entry_index_3 < 0x62);

        entry_index_2 = 0x1C;
        entry_slot_2 = &catalog_display_node_slots[entry_index_2];
        do {
            do {
                entry_2 = *entry_slot_2;
            } while (0);
            entry_index_2++;
            entry_2->handler = 0;
            entry_slot_2 += 1;
        } while (entry_index_2 < 0x1E);
    case 19:
    default:
        break;
    }
}
