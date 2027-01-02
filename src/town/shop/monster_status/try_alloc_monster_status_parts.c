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
#include "town/shop/monster_status_initialization_g00634.h"

s32 try_alloc_monster_status_parts(ShopFirstCallbackObject *status, s32 entry_count) {
    s32 success = 0;
    ItemMenuPart **parts = rebuild_pointer_pool(status->allocations, entry_count, 12);
    status->parts = parts;
    if (parts != NULL) {
        status->resource_position.words.rotation_xy = display_vector_defaults.rotation_xy;
        status->resource_position.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        status->resource_position.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(parts, &status->resource_position, TOWN_STATUS_PART_COUNT);
        success = 1;
    }
    return success;
}
