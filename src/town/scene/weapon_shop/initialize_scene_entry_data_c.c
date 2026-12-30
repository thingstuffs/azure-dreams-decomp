#include "town/data.h"
#include "common.h"
#include "town/scene_entry_sources.h"
#include "town/scene/data_access.h"
#include "town.h"

/* Makes the object sets of this scene the active ones. */
void install_weapon_shop_object_sets(void) {
    weapon_shop_active_sets = weapon_shop_object_sets;
}
