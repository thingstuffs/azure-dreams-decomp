#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_grid_data.h"

extern void initialize_linked_value_records(void);
extern void backup_and_clear_linked_values(void *);
extern void restore_linked_values_from_backup(void *);

/* Initializes, updates, or clears town objects according to the current action. */
/* The display vector halfword at +2, read as master did through a local view. */
typedef struct S_801260E8_4 {
    u8 pad_00[0x2];
    u16 unk_02;
} S_801260E8_4;

void animate_catalog_previous_detail(CatalogDisplay *context)
{
    s32 action_index;
    s32 object_index;
    s32 initial_offset;
    s8 *initial_base;
    TownInitialPosition *initial_data;
    ItemMenuPart *target_object;
    S_801260E8_4 *object_data;
    void *data_word;
    u16 object_word;

    action_index = (s16)(context->transition_frame - 1);
    switch (action_index) {
    case 0:
    {
        context->parts.nodes[28]->handler = 0;
    }
        initialize_linked_value_records();
        refresh_catalog_secondary_detail(context);
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(context);
        swap_catalog_paired_entries(context);
        backup_and_clear_linked_values(context);
        {
            s32 clear_index;
            ItemMenuPart **clear_base;
            ItemMenuPart **clear_cursor;
            ItemMenuPart *clear_entry;

            clear_index = 14;
            clear_base = catalog_display_node_slots;
            clear_cursor = &clear_base[14];
            do {
                clear_entry = *clear_cursor++;
                clear_index += 1;
                clear_entry->handler = 0;
            } while (clear_index < 16);
        }
        return;
    case 7:
        object_index = 14;
        initial_base = (s8 *)catalog_grid_layout;
        initial_offset = 0;
        do {
            initial_data = (TownInitialPosition *)((u32)initial_offset + (unsigned long)initial_base);
            initial_offset += 8;
            target_object = catalog_display_node_slots[object_index];
            data_word = initial_data->data;
            object_index += 1;
            target_object->handler = data_word;
        } while (object_index < 16);
    case 8:
    case 9:
    case 10:
        object_index = 14;
        do {
            object_data = (S_801260E8_4 *)catalog_display_node_slots[object_index]->vector;
            object_word = object_data->unk_02;
            object_index += 1;
            object_data->unk_02 = (u16)(object_word - 0x100);
        } while (object_index < 28);
        return;
    case 11:
        restore_linked_values_from_backup(context);
    case 12:
    case 13:
    case 14:
        object_index = 14;
        do {
            object_data = (S_801260E8_4 *)catalog_display_node_slots[object_index]->vector;
            object_word = object_data->unk_02;
            object_index += 1;
            object_data->unk_02 = (u16)(object_word - 0x100);
        } while (object_index < 28);
        break;
    case 16:
        swap_catalog_paired_entries(context);
        {
            s32 clear_index;
            ItemMenuPart **clear_base;
            ItemMenuPart **clear_cursor;
            ItemMenuPart *clear_entry;

            clear_index = 14;
            clear_base = catalog_display_node_slots;
            clear_cursor = &clear_base[14];
            do {
                clear_entry = *clear_cursor++;
                clear_index += 1;
                clear_entry->handler = 0;
            } while (clear_index < 28);
        }
    case 19:
    default:
        break;
    }
}

/* MECHANISM: The one-argument ABI plus external 20-way table/local epilogue edges yields the
   retail 0x18 frame and CFG. Scoped clear-loop locals recover v1/v0 coloring and the cursor
   delay slot; a0/a1 loop roles plus load-boundary keeps preserve the remaining schedules. */
