#include "town/shop/item.h"
#include "town/shop.h"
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

void clear_stored_item_page_text_and_fill_names(StorageOwner *storage) {
    clear_item_menu_entry_groups_c(storage->parts);
    populate_paged_entries_with_brightness(&storage->parts[ITEM_PART_NAME_BASE],
                                           &storage->owner->groups[ITEM_MOVE_MENU_STORAGE],
                                           storage->owner->lists[ITEM_MOVE_MENU_STORAGE]);
}
