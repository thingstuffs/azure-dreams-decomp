#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"
#include "engine/graphics.h"

/* Copies all three words of display_vector_defaults into each object vector. */
void apply_display_vector_defaults(ItemMenuPart **objects, s32 object_count)
{
    s32 object_index;

    for (object_index = 0; object_index < object_count; object_index++, objects++) {
        (*objects)->vector->words.rotation_xy = display_vector_defaults.rotation_xy;
        (*objects)->vector->words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        (*objects)->vector->words.offset_yz = display_vector_defaults.offset_yz;
    }
}
