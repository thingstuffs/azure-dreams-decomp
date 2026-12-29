#include "town/data.h"
#include "town/scene/event.h"
#include "town/scene/event/dispatch_resources.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"



#include "town/scene/apply_global_pointer_deltas_a_g01232.h"
#include "modules/town_ovl_4d9100.h"


/* Initialize scene 48 flags and install Vivian's outing object sets and default script. */
void init_vivian_outing_sets_and_script(void) {
    init_sbs48_scene_flags();
    vivian_outing_active_sets = vivian_outing_object_sets;
    town_scene_root->position->default_script = vivian_outing_default_script;
}
