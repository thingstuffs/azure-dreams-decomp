#include "town/data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/service.h"

/* Turns the camera to the fixed place 0x680, 0x500, -0x100. */
void aim_theater_camera_at_fixed_point(void) {
    Fixed1616 coordinate; /* its fraction is never set */

    coordinate.w.i = 0x680;
    theater_camera_target.x = coordinate;
    coordinate.w.i = 0x500;
    theater_camera_target.y = coordinate;
    coordinate.w.i = -0x100;
    theater_camera_target.z = coordinate;
    town_scene_root->services->tcame_chase_set(0);
    town_scene_root->services->tcame_chase_fix(&theater_camera_target);
}
