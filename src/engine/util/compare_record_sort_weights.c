#include "engine/util.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "slus/data.h"

/* The sorter passes the addresses of two item pointers in the list. */
s32 compare_record_sort_weights(void *left, void *right)
{
    DungeonItemEntry **left_slot = left;
    DungeonItemEntry **right_slot = right;

    return record_sort_key_weights[(*left_slot)->kind] - record_sort_key_weights[(*right_slot)->kind];
}
