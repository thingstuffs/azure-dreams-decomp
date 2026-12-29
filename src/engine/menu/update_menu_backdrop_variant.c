#include "common.h"
#include "engine/menu.h"

/* Shows right_glow when the linked selection is nonzero and left_glow when it is zero; does nothing without a
 * selection. */
void update_menu_backdrop_variant(SevenEntryMenuBackdropBody *backdrop)
{
    if (backdrop->selection != 0) {
        if (*backdrop->selection != 0) {
            backdrop->nodes[BACKDROP_LEFT_GLOW].draw_commands = 0;
            backdrop->nodes[BACKDROP_RIGHT_GLOW].draw_commands = backdrop->right_glow;
        } else {
            backdrop->nodes[BACKDROP_LEFT_GLOW].draw_commands = backdrop->left_glow;
            backdrop->nodes[BACKDROP_RIGHT_GLOW].draw_commands = 0;
        }
    }
}
