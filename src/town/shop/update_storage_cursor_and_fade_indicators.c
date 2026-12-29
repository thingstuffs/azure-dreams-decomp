#include "town/person/four_slot_object_owner_g00628.h"
#include "engine/graphics.h"
#include "town/shop/item/update_item_menu_record_g01150.h"
#include "engine/effect.h"

void update_storage_cursor_and_fade_indicators(StorageOwner *storage)
{
    advance_timed_tagged_stream(&storage->cursor);
    fade_color_to_gray(storage->parts[ITEM_PART_PREVIOUS_PAGE], 0);
    fade_color_to_gray(storage->parts[ITEM_PART_NEXT_PAGE], 0);
}
