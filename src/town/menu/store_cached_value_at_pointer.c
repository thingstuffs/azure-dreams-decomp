#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "town/data.h"

/* Store selected_menu_value at the location pointed to by selected_menu_value_target. */
void store_cached_value_at_pointer(void) {
    *selected_menu_value_target = selected_menu_value;
}
