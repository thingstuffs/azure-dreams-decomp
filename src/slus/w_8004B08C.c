#include "engine/util.h"
#include "slus/sort_rank_81540.h"
#include "slus.h"
#include "sdk/memory.h"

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
    saved_entries[count] = 0;
    sort_with_comparator(group, count, 4, compare_record_sort_weights);
    group_category = 0;
    while (*group != 0) {
        if (group == 0) {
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
