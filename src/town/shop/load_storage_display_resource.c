#include "town/shop.h"
#include "shared/menu_display.h"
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

s32 load_storage_display_resource(ShopFirstCallbackObject *status, s32 resource) {
    s32 success = 0;
    ItemMenuPart **parts = rebuild_pointer_pool(status->allocations, resource, 12);
    status->parts = parts;
    if (parts != 0) {
        status->resource_position.words.unk0 = display_vector_defaults.unk0;
        status->resource_position.words.unk4 = display_vector_defaults.unk4;
        status->resource_position.words.unk8 = display_vector_defaults.unk8;
        set_menu_part_vectors(parts, &status->resource_position, 24);
        success = 1;
    }
    return success;
}
