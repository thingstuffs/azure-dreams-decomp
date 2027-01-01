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

void refresh_stored_item_page(StorageOwner *storage) {
    fill_storage_page_slots(storage);
    clear_stored_item_page_text_and_fill_names(storage);
    update_storage_page_indicators(storage);
    fill_stored_item_page_labels(&storage->parts[ITEM_PART_LABEL_BASE], storage);
}
