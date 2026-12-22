/* Target interpolation. */
#include "town/map/target_interpolation_g00573.h"
#include "town/map.h"

/* Reset state when the value source changes; otherwise copy its three values. */
void follow_camera_target(TownCameraState *camera) {
    ObjectPosition *values;

    values = camera->target;
    if (values != camera->previous_target) {
        camera->steps = 9;
        camera->track_target = interpolate_camera_to_target;
        camera->unk14 = 0;
        camera->unk18 = 0;
        camera->unk1C = 0;
        camera->previous_target = values;
        interpolate_camera_to_target(camera);
        return;
    }
    camera->position.x = values->x.v;
    camera->position.y = camera->target->y.v;
    camera->position.z = camera->target->z.v;
}

/* Restart interpolation when the target changes, otherwise advance toward its position. */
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
