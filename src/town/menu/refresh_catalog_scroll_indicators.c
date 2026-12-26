#include "common.h"
#include "town/menu/catalog.h"
#include "town/scene/motion.h"

/*
 * Refreshes the catalog arrows from the current scroll position with the supplied callback
 * arguments.
 */
void refresh_catalog_scroll_indicators(CatalogDisplay *display) { update_catalog_scroll_indicators(display); }
