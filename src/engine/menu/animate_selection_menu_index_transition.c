#include "common.h"
#include "engine/effect.h"
#include "engine/menu.h"
#include "slus.h"

/*
 * Reorders and interpolates the menu entries, then installs the idle callback when the previous
 * counter value reaches the limit.
 */
void animate_selection_menu_index_transition(AnimatedSelectionMenuBody *menu) {
    reorder_selection_menu_entries(menu);
    if (menu->transition_tick++ >= menu->transition_frames) {
        menu->animate = noop_selection_menu_animation_idle;
    }
}
