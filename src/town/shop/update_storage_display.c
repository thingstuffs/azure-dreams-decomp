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

void update_storage_display(StorageOwner *storage) {
    forward_source_data_to_component(storage);
    refresh_storage_page(storage);
    update_storage_page_indicators(storage);
    forward_record_fields_to_page_loader(&storage->parts[26], storage);
}
