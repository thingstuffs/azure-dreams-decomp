/* Midpoint tracking. */
#include "town/map/track_camera_midpoint.h"
#include "town/map.h"

/* Restart tracking when the current point changes; otherwise update the midpoint. */
void track_camera_midpoint(TownCameraState *camera) {
    ObjectPosition *current;

    current = camera->target;
    if (current != camera->previous_target) {
        camera->steps = 9;
        camera->track_target = blend_camera_toward_midpoint;
        camera->unk14 = 0;
        camera->unk18 = 0;
        camera->unk1C = 0;
        camera->previous_target = camera->target;
        blend_camera_toward_midpoint(camera);
        return;
    }
    camera->position.x = (current->x.v + camera->midpoint_partner->x.v) / 2;
    camera->position.y = (camera->target->y.v + camera->midpoint_partner->y.v) / 2;
    camera->position.z = (camera->target->z.v + camera->midpoint_partner->z.v) / 2;
}

/* Reset on target changes or move toward the midpoint of the two targets. */
void blend_camera_toward_midpoint(TownCameraState *camera) {
    ObjectPosition *target;

    target = camera->target;
    if (target != camera->previous_target) {
        camera->steps = 9;
        camera->unk14 = 0;
        camera->unk18 = 0;
        camera->unk1C = 0;
        camera->previous_target = camera->target;
        track_camera_midpoint(camera);
        return;
    }
    camera->position.x += (((target->x.v + camera->midpoint_partner->x.v) / 2) - camera->position.x) / camera->steps;
    camera->position.y +=
        (((camera->target->y.v + camera->midpoint_partner->y.v) / 2) - camera->position.y) / camera->steps;
    camera->position.z +=
        (((camera->target->z.v + camera->midpoint_partner->z.v) / 2) - camera->position.z) / camera->steps;
    camera->steps--;
    if (camera->steps <= 0) {
        camera->track_target = track_camera_midpoint;
    }
}
