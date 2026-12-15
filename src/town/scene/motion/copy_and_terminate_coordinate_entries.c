#include "town/scene/motion/coordinate_entries.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"
#include "engine/item.h"
#include "shared/record_ptrs.h"

extern DungeonItemEntry coordinate_entry_list_header;

/* Copy the header and active items, flag zero secondary values and terminate the list. */
u8 *copy_and_terminate_coordinate_entries(u8 *buffer)
{
    DungeonItemEntry *result;
    ItemCategory *categories;
    void **entry_ptr;
    DungeonItemEntry *write_ptr;
    TownStateRecord *entry_list;
    Rec_D_80016000 *state;
    u8 kind;
    u8 subtype;

    result = (DungeonItemEntry *)buffer;
    state = town_scene_root;
    categories = state->unk_24->item_categories;
    *result = coordinate_entry_list_header;

    state = town_scene_root;
    entry_list = state->town_state;
    entry_ptr = entry_list->entries;
    write_ptr = result + 1;
    if (*entry_ptr != 0) {
        do {
            DungeonItemEntry *item = *entry_ptr;

            *write_ptr = *item;
            kind = write_ptr->kind;
            subtype = write_ptr->subtype;
            if ((s16)((ItemRecord *)categories[kind].records)[subtype].value1 == 0) {
                write_ptr->flags |= 0x80;
            }
            entry_ptr++;
            write_ptr++;
        } while (*entry_ptr != 0);
    }
    *(s32 *)write_ptr = 0;
    return buffer;
}
