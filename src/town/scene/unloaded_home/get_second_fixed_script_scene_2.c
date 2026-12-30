#include "common.h"
#include "town/scene.h"
#include "town/scene/paired_scene_data.h"


/* Return the address of paired_scene_second_fixed_script. */
u8 *get_second_fixed_script(void) {
    return paired_scene_second_fixed_script;
}
