#include "engine/menu.h"
#include "common.h"
#include "engine/effect.h"
#include "engine/menu/selection_menu.h"

/* Reinitializes the object, sets up its sub-objects, and initializes its linked object. */
void init_gauge_object(MenuSelectionBody *object, s32 selection)
{
    set_gauge_context(object, selection);
    init_gauge_blocks(object, &object->gauge, &object->gauge_block, &object->gauge_vector);
    initialize_gauge_menu_display_rows(object->widgets, object, selection);
}
