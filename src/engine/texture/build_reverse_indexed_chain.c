#include "common.h"
#include "engine/texture.h"
#include "shared/item_menu.h"

/* Builds a reversed list of indexed nodes until an index reaches the limit and returns its head. */
ItemMenuPart *build_reverse_indexed_chain(void *table, const u8 *indices, s32 index_limit) {
    ItemMenuPart **node_table = table;
    ItemMenuPart *head = 0;

    if (*indices < index_limit) {
        do {
            node_table[*indices]->next = head;
            head = node_table[*indices];
            indices++;
        } while (*indices < index_limit);
    }

    return head;
}
