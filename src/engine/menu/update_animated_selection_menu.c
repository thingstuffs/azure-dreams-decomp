#include "common.h"
#include "engine/menu.h"

/* Animate the menu, then handle selection input. */
void update_animated_selection_menu(AnimatedSelectionMenuBody *menu) {
    menu->animate(menu);
    handle_animated_selection_menu_input(menu);
}
