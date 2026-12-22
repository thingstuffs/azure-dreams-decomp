#include "town/scene/motion/coordinate_entries.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"
#include "engine/item.h"
#include "shared/record_ptrs.h"


/* Copy the header and active items, flag zero secondary values and terminate the list. */
DungeonItemEntry *copy_and_terminate_coordinate_entries(DungeonItemEntry *buffer)
{
    ItemCategory *categories;
    DungeonItemEntry **entry_ptr;
    DungeonItemEntry *write_ptr;
    GameState *entry_list;
    TownResourceContext *state;
    u8 kind;
    u8 subtype;

    state = town_scene_root;
    categories = state->links->item_categories;
    *buffer = coordinate_entry_list_header;

    state = town_scene_root;
    entry_list = state->town_state;
    entry_ptr = entry_list->item_list;
    write_ptr = buffer + 1;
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
