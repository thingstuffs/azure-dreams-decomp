#include "shared/sprite_frame_state.h"
/* Updates object motion states and timed target adjustments using distance checks. */
#include "common.h"

#include "shared/entity_objects.h"
#include "slus.h"
#include "town/minigame.h"
#include "town/minigame/object.h"
#include "town/person.h"

/* Returns whether the absolute signed distance exceeds the supplied limit. */
static __inline__ s16 distance_exceeds(s32 limit, s32 distance) {
    return limit < __builtin_abs(distance);
}

extern s32 service_script_controller(); /* Unprototyped: retail call passes more arguments than the callee reads */
static s32 state;


/* Updates the object state, position, and timed target adjustments. */
void update_proximity_triggered_object(ObjectStatePositionObject *self, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    s32 countdown;
    s32 phase;
    ObjectStatePositionObject *object = self;
    s32 y_limit;
    s32 phase_or_angle;
    s32 base_y;

    countdown = (u16)object->countdown;
    base_y = position->y.v;
    phase = object->phase;
    countdown--;
    object->countdown = countdown;
    y_limit = base_y + 0x800000;
    switch (phase) {
    case 0:
    case 3:
    {
        s32 threshold;
        s32 x_distance;
        s32 target_x;

        x_distance = view_reference_entity.x.v;
        target_x = position->x.v;
        x_distance -= target_x;
        threshold = 0x3FFFFF;

        threshold = distance_exceeds(threshold, x_distance);
        if (threshold != 0) {
            return;
        }
        if (service_script_controller(target_x, position, mesh_sprite) == 0) {
            return;
        }
        if (check_town_target_and_callback(object) == 0) {
            return;
        }
        SD_Call(0x50B);
        phase_or_angle = (u16)object->phase;
        threshold = 32;
        object->countdown = threshold;
        object->phase = phase_or_angle + 1;
        return;
    }

    case 1:
    {
        s32 below_limit;

        below_limit = view_reference_entity.y.v < y_limit;
        if (below_limit != 0) {
            view_reference_entity.y.v += 0x40000;
        }
        phase_or_angle = (u16)mesh_sprite->rotation[2] - 32;
        break;
    }

    case 2:
    case 5:
        if (service_script_controller((s32)self, position, mesh_sprite) != 0) {
            if (check_town_target_and_callback(object) != 0) {
                return;
            }
        }
        object->phase = (object->phase + 1) % 6;
        return;

    case 4:
        phase_or_angle = (u16)mesh_sprite->rotation[2] + 32;
        break;
    default:
        return;
    }
    mesh_sprite->rotation[2] = phase_or_angle;
    if (object->countdown > 0) {
        return;
    }
    phase_or_angle = (u16)object->phase;
    object->phase = phase_or_angle + 1;
}

