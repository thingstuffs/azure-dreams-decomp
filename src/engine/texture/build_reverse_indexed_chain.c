#include "common.h"
#include "engine/texture.h"

typedef struct S_800491F4 {
    u8 pad_00[0xC];
    struct S_800491F4 *next;
} S_800491F4;

/* Builds a reversed list of indexed nodes until an index reaches the limit and returns its head. */
S_800491F4 *build_reverse_indexed_chain(void *table, const u8 *indices, s32 index_limit) {
    S_800491F4 **node_table = table;
    S_800491F4 *head = 0;

    if (*indices < index_limit) {
        do {
            node_table[*indices]->next = head;
            head = node_table[*indices];
            indices++;
        } while (*indices < index_limit);
    }

    return head;
}
