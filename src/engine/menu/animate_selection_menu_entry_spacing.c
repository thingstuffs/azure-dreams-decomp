#include "common.h"
#include "engine/menu.h"
#include "slus.h"
#include "shared/menu_display.h"

/* Space the entries evenly and widen the spacing with every call; past 32 it stays at 32 and the animation ends. */
void animate_selection_menu_entry_spacing(AnimatedSelectionMenuBody *obj)
{
    s32 spacing = obj->spacing;
    s32 index;

    if (spacing > 0x20) {
        spacing = 0x20;
        obj->animate = noop_selection_menu_animation_idle;
    }
    for (index = 0; index < obj->count; index++) {
        menu_entry_display_head(obj->entries[index])->block->fields.x = index * spacing + 0x18;
    }
    obj->spacing = spacing + ((0x28 - spacing) >> 3);
}
