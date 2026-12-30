/* Target interpolation. */
#include "town/map/single_target_camera_tracking.h"
#include "town/map.h"

/* Hold the camera on its target; when the target changes, start a nine step move to it with
 * interpolate_camera_to_target. */
void follow_camera_target(TownCameraState *camera) {
    ObjectPosition *target;

    target = camera->target;
    if (target != camera->previous_target) {
        camera->steps = 9;
        camera->track_target = interpolate_camera_to_target;
        camera->unk14 = 0;
        camera->unk18 = 0;
        camera->unk1C = 0;
        camera->previous_target = target;
        interpolate_camera_to_target(camera);
        return;
    }
    camera->position.x = target->x.v;
    camera->position.y = camera->target->y.v;
    camera->position.z = camera->target->z.v;
}

/* Move the camera toward its target over the remaining steps, then go back to follow_camera_target; a new target is
 * snapped to at once. */
void interpolate_camera_to_target(TownCameraState *camera) {
    ObjectPosition *target;

    target = camera->target;
    if (target != camera->previous_target) {
        camera->steps = 9;
        camera->unk14 = 0;
        camera->unk18 = 0;
        camera->unk1C = 0;
        camera->previous_target = target;
        follow_camera_target(camera);
        return;
    }
    camera->position.x += (target->x.v - camera->position.x) / camera->steps;
    camera->position.y += (camera->target->y.v - camera->position.y) / camera->steps;
    camera->position.z += (camera->target->z.v - camera->position.z) / camera->steps;
    camera->steps--;
    if (camera->steps <= 0) {
        camera->track_target = follow_camera_target;
    }
}
