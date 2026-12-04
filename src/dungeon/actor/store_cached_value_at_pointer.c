#include "common.h"
#include "shared/menu_values.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"

/* Existing-identity bank: words 0..84 are byte-proven data, not C code. */

/* Store selected_menu_value at the destination pointed to by selected_menu_value_target. */
void store_cached_value_at_pointer(void) {
    *selected_menu_value_target = selected_menu_value;
}
