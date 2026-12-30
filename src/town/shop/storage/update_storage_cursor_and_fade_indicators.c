#include "town/shop/storage_list_display_setup.h"
#include "engine/graphics.h"
#include "town/shop/item_menu/inventory_input_and_page_updates.h"
#include "engine/effect.h"

void update_storage_cursor_and_fade_indicators(StorageOwner *storage)
{
    advance_timed_tagged_stream(&storage->cursor);
    fade_color_to_gray(storage->parts[ITEM_PART_PREVIOUS_PAGE], 0);
    fade_color_to_gray(storage->parts[ITEM_PART_NEXT_PAGE], 0);
}
