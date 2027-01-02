#include "common.h"
#include "town/shop/storage_command_display_setup.h"
#include "engine/util.h"
#include "town/shop.h"
#include "shared/item_menu.h"
#include "engine/text.h"

/*
 * Updates four display elements in the selected slot from the owner and layout, creating paired
 * text values with modes one and 0x90 and offsetting the second copy by (-1, +1).
 */
void init_storage_command_slot(StorageMenuObject *owner, EntityDisplayLayout *layout, s32 slot_index) {
    ItemMenuPart *element;

    element = (owner->parts + slot_index)[0];
    element->handler = &owner->strips->short_list;
    element->position->x = layout->frame_x;
    element->position->y = layout->frame_y;
    element = (owner->parts + slot_index)[12];
    element->handler = layout->icon_handler;
    element->position->x = layout->icon_x;
    element->position->y = layout->icon_y;
    element = (owner->parts + slot_index)[6];
    element->handler = create_label_glyph_entries(layout->label, GLYPH_LABEL_STYLE);
    element->position->x = layout->label_x;
    element->position->y = layout->label_y;
    element = (owner->parts + slot_index)[18];
    element->handler = create_label_glyph_entries(layout->label, GLYPH_LABEL_SHADOW_STYLE);
    element->position->x = layout->label_x - 1;
    element->position->y = layout->label_y + 1;
}
