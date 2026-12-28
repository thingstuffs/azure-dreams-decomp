#include "town/data.h"
#include "town/scene/event.h"
#include "town/scene/event/dispatch_resources.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"



#include "town/scene/apply_global_pointer_deltas_a_g01232.h"
#include "modules/town_ovl_4d9100.h"


/* Run setup and install the global and context pointers. */
void init_vivian_outing_sets_and_script(void) {
    init_sbs48_scene_flags();
    vivian_outing_active_sets = &vivian_outing_entry_data;
    town_scene_root->position->default_script = vivian_outing_default_script;
}
