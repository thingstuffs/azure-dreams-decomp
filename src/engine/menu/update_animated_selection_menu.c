#include "common.h"
#include "engine/menu.h"

/* Call the object's callback, then run its follow-up routine. */
void update_animated_selection_menu(AnimatedSelectionMenuBody *menu) {
    menu->animate(menu);
    handle_animated_selection_menu_input(menu);
}
