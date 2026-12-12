#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

extern TownObjectSet town_object_set_table;
#include "town/data.h"

/* Stores the address of D_800160D0 in installed_object_sets. */
void install_object_set_table(void) {
    installed_object_sets = &town_object_set_table;
}
