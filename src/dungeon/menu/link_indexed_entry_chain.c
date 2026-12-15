#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "shared/menu_display.h"

#include "shared/object_node.h"

/* Link entries to their predecessors in the selected index order and return the last entry. */
MenuDisplayNode *link_indexed_entry_chain(MenuDisplayNode *nodes, s32 use_alt_order) {
    MenuDisplayNode *prev_entry;
    u8 *index_ptr;
    u8 *index_order;
    u8 entry_index;

    prev_entry = 0;
    if (use_alt_order != 0) {
        index_order = menu_entry_link_order_alt;
    } else {
        index_order = &menu_entry_link_order;
    }
    if (*index_order < 9U) {
        index_ptr = index_order;
        do {
            nodes[*index_ptr].next = prev_entry;
            entry_index = *index_ptr;
            index_ptr += 1;
            prev_entry = &nodes[entry_index];
        } while ((u8) *index_ptr < 9U);
    }
    return prev_entry;
}
