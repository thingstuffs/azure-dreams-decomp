#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "town/menu.h"
#include "town/menu/catalog.h"

// Set the linked object's flag, process the embedded data, and signal an update.
void close_catalog_and_restore_textures(CatalogDisplay *object)
{
    object->owner->flags |= 0x2000;
    release_null_terminated_entries(object->allocations);
    NODE_HEADER(object)->flags =
        (u16)(NODE_HEADER(object)->flags | NODE_REMOVE);
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    load_variant_texture_set();
}
