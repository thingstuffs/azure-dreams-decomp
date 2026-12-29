#include "town/shop.h"
#include "shared/resident_resources.h"
#include "shared/object_flags.h"
#include "engine/item.h"
#include "engine/node.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "slus.h"
#include "town.h"
#include "town/person.h"
#include "town/shop/object.h"
#include "town/shop/state.h"
#include "town/shop/shop_window_layout_g00610.h"

void initialize_storage_cursor(StorageOwner *storage) {
    initialize_scaled_entry_cursor(&storage->cursor, &shop_cursor_template, &storage->parts[ITEM_PART_CURSOR]->handler);
    storage->parts[ITEM_PART_SECOND_CURSOR]->handler = cached_item_secondary_cursor;
}
