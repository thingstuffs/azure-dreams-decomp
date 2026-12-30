#include "common.h"
#include "town/scene.h"
#include "town/system/collision/motion_list_colliders.h"

/* Initializes both town_motion_list links to the list sentinel. */
void init_town_motion_list(void) {
    town_motion_list.prev = &town_motion_list;
    town_motion_list.next = &town_motion_list;
}
