/* Category sorting of item entries, with discovery-rank comparisons through a shared rank table. */
#include "engine/menu/category_sort.h"
#include "common.h"
#include "engine/item.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "sdk/memory.h"
#include "slus.h"

static u8 *current_sort_rank_table = NULL;

/* Count entries in a NULL-terminated pointer array. */
s32 count_pointer_list_entries(DungeonItemEntry **entries) {
    DungeonItemEntry **list;
    s32 count;

    list = entries;
    count = 0;
    if (*list != NULL) {
        do {
            list++;
            count++;
        } while (*list != NULL);
    }
    return count;
}

/* Sort comparator: order two items by the rank their first byte has in current_sort_rank_table. */
int compare_mapped_leading_bytes(void *left, void *right) {
    DungeonItemEntry **left_slot = left;
    DungeonItemEntry **right_slot = right;

    return current_sort_rank_table[(*left_slot)->subtype] - current_sort_rank_table[(*right_slot)->subtype];
}

/* Sort elements in place by selection sort using the supplied comparator. */
void selection_sort_elements(u8 *base, s32 count, s32 size, s32 (*compar)(void *, void *)) {
    u8 swap_buffer[0x100];
    u8 *swap_data;
    s32 sort_index;
    s32 scan_index;
    u8 *best;
    u8 *candidate;
    u8 *current;

    current = base;
    if (count != 0) {
        sort_index = 0;
        if (count - 1 > 0) {
            swap_data = swap_buffer;
            do {
                best = current;
                scan_index = sort_index + 1;
                candidate = current + size;
                for (; scan_index < count; scan_index++) {
                    if (compar(best, candidate) > 0) {
                        best = candidate;
                    }
                    candidate += size;
                }
                memcpy(swap_data, current, size);
                memcpy(current, best, size);
                memcpy(best, swap_data, size);
                sort_index++;
                current += size;
            } while (sort_index < count - 1);
        }
    }
}

/* Use in-place selection sort with the supplied comparator. */
void sort_with_comparator(void *base, s32 count, s32 size, s32 (*compar)(void *, void *)) {
    selection_sort_elements(base, count, size, compar);
}

/* Returns how many items at the start of the NULL-ended table have the same kind as the first.
 */
s32 count_entries_matching_first(DungeonItemEntry **entries) {
    s32 count;
    s32 first_kind;
    DungeonItemEntry **entry;

    entry = entries;
    first_kind = (*entry)->kind;
    count = 0;
    /* BUG: the table ends in a null pointer, and retail loads the kind through each entry before the cursor test
     * (0x8004AFFC, 0x8004B004), so at the terminator it reads the kind byte at address 1 through a null item.
     * Harmless on the console: the low 64 KB is mapped kernel RAM, so the load does not fault. */
    while (entry != NULL && (*entry)->kind == first_kind) {
        entry += 1;
        count += 1;
    }
    return count;
}

/* Mark unmarked slots with the one-based positions of matching entries in a NULL-terminated list. */
void stamp_first_matching_entry_ranks(u8 *marks, DungeonItemEntry **entries, s32 match_key) {
    s32 entry_index;
    DungeonItemEntry *entry;

    entry_index = 0;
    while (*entries != NULL) {
        entry = *entries;
        if (entry->kind == match_key) {
            u8 *mark_slot = &marks[entry->subtype];
            if (*mark_slot == 0) {
                *mark_slot = entry_index + 1;
            }
        }
        entries++;
        entry_index++;
    }
}

/* Sorts entries by category, then orders each group using discovery ranks from the original list. */
void sort_entries_by_category(DungeonItemEntry **entries) {
    DungeonItemEntry *original_entries[0x40];
    u8 discovery_ranks[0x80];
    s32 count;
    s32 group_category;
    DungeonItemEntry **group;
    DungeonItemEntry **saved_entries;

    current_sort_rank_table = discovery_ranks;
    group = entries;
    count = count_pointer_list_entries(entries);
    saved_entries = original_entries;
    memcpy(saved_entries, group, count * 4);
    saved_entries[count] = NULL;
    sort_with_comparator(group, count, 4, compare_record_sort_weights);
    group_category = 0;
    while (*group != NULL) {
        if (group == NULL) {
            break;
        }
        if ((*group)->kind != group_category) {
            group_category = (*group)->kind;
            bzero(discovery_ranks, sizeof(discovery_ranks));
            count = count_entries_matching_first(group);
            stamp_first_matching_entry_ranks(discovery_ranks, original_entries, group_category);
            sort_with_comparator(group, count, 4, compare_mapped_leading_bytes);
            group += count;
        }
    }
}
