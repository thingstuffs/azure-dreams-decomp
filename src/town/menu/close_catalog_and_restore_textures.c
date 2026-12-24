#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "town/menu.h"
#include "town/menu/catalog.h"

// Set the linked object's flag, process the embedded data, and signal an update.
void close_catalog_and_restore_textures(CatalogDisplay *display)
{
    display->owner->flags |= NODE_TASK_DONE;
    release_null_terminated_entries(display->allocations);
    NODE_MARK_REMOVE(display);
    load_variant_texture_set();
}
