#include "town/data.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "m2c_compat.h"
#include "town/scene/position_entries.h"



extern M2C_UNK D_80018AE4;
extern ScenePositionEntry D_80018B38;


/* Initializes the global and current record's data pointers. */
void init_scene_and_position_record_pointers(void) {
    nico_house_active_sets = &D_80018AE4;
    town_scene_root->position->default_script = &D_80018B38;
}
