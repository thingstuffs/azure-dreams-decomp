/* The selection menu of an actor: its entries, their order and the entry chosen. */
#include "common.h"
#include "slus.h"
#include "engine/menu.h"
#include "dungeon/menu_cache.h"
#include "engine/effect.h"
#include "slus/data.h"
#include "engine/runtime.h"

/* Return without performing any work. */
void noop_selection_menu_animation_idle(AnimatedSelectionMenuBody *unused) {
}

/* Sort operands are addresses of entry-pointer slots. The caller supplies the slot width. */
s32 compare_selection_menu_entry_order(void *left, void *right) {
    ObjectNodeHeader *const *left_entry = left;
    ObjectNodeHeader *const *right_entry = right;

    return menu_entry_display_head(*left_entry)->block->fields.depth -
           menu_entry_display_head(*right_entry)->block->fields.depth;
}

/* Sorts and relinks the list entries, then runs the list update hooks. */
void reorder_selection_menu_entries(AnimatedSelectionMenuBody *list) {
    ObjectNodeHeader *sorted[4];
    s32 index;

    index = 0;
    if (list->count > 0) {
        do {
            ObjectNodeHeader *entry = list->entries[index];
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

/* Lists the primary actor and its familiars in the menu and keeps their count. */
void init_menu_record_value(AnimatedSelectionMenuBody *menu) {
    menu->count = list_menu_actor_records_with_primary(menu->actors);
}

/* Place each actor's entry using the selected row, then set up a one-frame transition and reorder the entries.
 * Return zero if allocation fails. */
s32 create_animated_selection_menu_entries(AnimatedSelectionMenuBody *menu) {
    ObjectNodeHeader *entry;
    s32 entry_index;
    u8 position;

    for (entry_index = 0; entry_index < menu->count; entry_index++) {
        position = selection_menu_animation_keys[menu->selected_index][entry_index];
        entry = create_menu_entry_object(menu->actors[entry_index], entry_index, 24,
                                         position * 12 - 64,
                                         position * 30 + 512);
        menu->entries[entry_index] = entry;
        if (entry == NULL) {
            return 0;
        }
    }

    menu->transition_tick = 1;
    menu->transition_frames = 1;
    reorder_selection_menu_entries(menu);
    return 1;
}

/* Return the actor of the selected menu entry. */
ActorRecord *read_selected_menu_entry_word(ObjectNodeHeader *object) {
    AnimatedSelectionMenuBody *menu = NODE_BODY(object);
    int index = menu->selected_index;
    return menu->actors[index];
}

/* Return the familiar slot of the selected actor, or two for the primary actor. */
s32 resolve_selected_menu_entry(ObjectNodeHeader *object) {
    return get_menu_actor_index(read_selected_menu_entry_word(object));
}
