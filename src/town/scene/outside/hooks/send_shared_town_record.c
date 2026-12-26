#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/scene/hooks.h"
#include "town/data.h"





/* Pass shared_town_service_record and 0x14 to the object callback. */
void send_shared_town_record(void) {
    town_scene_root->services->door_open_demo_set_sub(&shared_town_service_record, 0x14);
}
