#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

#include "town/data.h"
#include "town/scene/object/active_sets.h"

/* Makes the object sets of this scene the installed ones. */
void install_object_set_table(void) {
    installed_object_sets = town_object_set_table;
}
