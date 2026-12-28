#include "shared/record_ptrs.h"
#include "shared/town_pointees.h"
#include "shared/resident_resources.h"

/* Sets the first script variable to 0x61. */
void set_script_var_0_to_97(void)
{
    town_scene_root->position->script_var_0 = 0x61;
}
