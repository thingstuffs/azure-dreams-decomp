#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "town/menu.h"
#include "town/menu/catalog.h"

// Close the catalog: mark its owner's task done, free its memory and reload the textures.
void close_catalog_and_restore_textures(CatalogDisplay *display) {
    display->owner->flags |= NODE_TASK_DONE;
    release_null_terminated_entries(display->allocations);
    NODE_MARK_REMOVE(display);
    load_variant_texture_set();
}
