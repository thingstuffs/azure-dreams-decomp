#include "common.h"
#include "town/shop/position.h"

/* The panel links its first status part in join_monster_status_display_chains. */
void set_monster_status_display_position(ItemMenuPart *display, s16 x, s16 y) {
    if (display != NULL) {
        display->next->position->x = x;
        display->next->position->y = y;
    }
}
