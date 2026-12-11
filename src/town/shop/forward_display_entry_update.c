#include "common.h"
#include "m2c_compat.h"
#include "town/shop.h"


/* Forward the object and value to fill_display_slots. */
#include "dungeon/menu_cache_stats.h"

void forward_display_entry_update(ActorRecord *object, ItemMenuPart **value) {
    fill_display_slots(object, value);
}
