#include "common.h"
#include "engine/effect.h"
#include "engine/menu.h"
#include "engine/graphics.h"

/* The first update of an opening selection menu: sets the opening ratio, hands over to
 * update_selection_menu_opening and already handles input. */
void start_selection_menu_opening(MenuSelectionBody *menu, struct ObjectPosition *unused_position,
                                  MenuDisplayNode *unused_gauge) {
    set_selection_menu_opening_ratio(&menu->gauge, menu->fade_ticks++, 3);

    menu->callback = update_selection_menu_opening;
    handle_selection_menu_input(menu);
}
