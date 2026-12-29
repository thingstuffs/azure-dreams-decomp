#ifndef TOWN_MENU_VIEW_STATE_H
#define TOWN_MENU_VIEW_STATE_H

#include "common.h"

/* create_flickering_triangle_spawner installs the view update on this body.
 * Each fading triangle keeps a pointer to it for camera and intensity updates. */
typedef struct {
    s16 base_x;
    s16 angle;
    u16 camera_x;
    u16 camera_y;
    s32 intensity_scale;
    s16 spawn_cooldown;
} FlickeringTriangleSpawner;

#endif
