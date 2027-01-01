#include "common.h"
#include "engine/menu.h"
#include "slus.h"
#include "shared/menu_display.h"

/* Space the entries horizontally. If spacing exceeds 32, use 32 for the positions and switch to idle.
 * A spacing of 32 stores 33 for the next call. */
void animate_selection_menu_entry_spacing(AnimatedSelectionMenuBody *obj) {
    s32 spacing = obj->spacing;
    s32 index;

    if (spacing > 32) {
        spacing = 32;
        obj->animate = noop_selection_menu_animation_idle;
    }
    for (index = 0; index < obj->count; index++) {
        menu_entry_display_head(obj->entries[index])->block->fields.x = index * spacing + 24;
    }
    obj->spacing = spacing + ((40 - spacing) >> 3);
}
