#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"
#include "town/scene/theater_event_data.h"


/* Returns the address of theater_fixed_entry_script. */
u8 *get_scene_entry_data_d(void) {
    return theater_fixed_entry_script;
}
