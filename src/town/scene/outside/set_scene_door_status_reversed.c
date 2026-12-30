#include "common.h"
#include "town/scene/service/dispatch_values.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
/* Pass scene_handler_request_record and 1 to the town service door_atari_on_off. */
void set_scene_door_status_reversed(void) {
    town_scene_root->services->door_atari_on_off(&scene_handler_request_record, 1);
}
