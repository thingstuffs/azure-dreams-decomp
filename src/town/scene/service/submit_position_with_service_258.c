#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/data.h"

/* Configures the active object with two 16.16 coordinates and a zero third component. */
void submit_position_with_service_258(void) {
    IntVector3 *fixed_coords;

    town_scene_root->services->callback_258(0xC);
    town_service_fixed_position.x = (u16)town_scene_root->position->x << 0x10;
    fixed_coords = &town_service_fixed_position;
    fixed_coords->y = (u16)town_scene_root->position->y << 0x10;
    fixed_coords->z = 0;
    town_scene_root->services->callback_224(fixed_coords);
    town_scene_root->services->callback_208(0);
}

/* MECHANISM: Declaring D_80016000 as a wide array holds its 0x80010000 page in s0,
   producing the 0x18 frame with only s0/ra saved and repeated 0x6000 page loads.
   Storing the shifted +4 field before zeroing +8 lets a0 become the record pointer in retail order. */
