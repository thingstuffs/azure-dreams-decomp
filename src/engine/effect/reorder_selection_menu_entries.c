#include "common.h"
#include "engine/effect.h"
#include "engine/menu.h"
#include "slus.h"

/* Sorts and relinks the list entries, then runs the list update hooks. */
void reorder_selection_menu_entries(AnimatedSelectionMenuBody *list) {
    AnimatedSelectionEntry *sorted[4];
    s32 index;

    index = 0;
    if (list->count > 0) {
        do {
            AnimatedSelectionEntry *entry = list->entries[index];
            sorted[index] = entry;
            index++;
        } while (index < list->count);
    }

    sort_with_comparator(sorted, list->count, sizeof(sorted[0]),
                         compare_selection_menu_entry_order);

    index = 0;
    if (list->count - 1 > 0) {
        do {
            void *current = sorted[index];
            void *next = sorted[index + 1];
            link_typed_list_node(current, next);
            index++;
        } while (index < list->count - 1);
    }

    interpolate_selection_menu_entry_coordinates(list);
    interpolate_selection_menu_entry_shade(list);
}
