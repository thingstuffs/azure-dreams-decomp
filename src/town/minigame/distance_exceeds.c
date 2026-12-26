#include "shared/sprite_frame_state.h"
/* Updates object motion states and timed target adjustments using distance checks. */
#include "common.h"

#include "shared/entity_objects.h"
#include "slus.h"
#include "engine/script.h"
#include "town/minigame.h"
#include "town/minigame/object.h"
#include "town/person.h"

/* Returns whether the absolute signed distance exceeds the supplied limit. */
static __inline__ s16 distance_exceeds(s32 limit, s32 distance) {
    return limit < __builtin_abs(distance);
}

static s32 state;


/* Updates the object state, position, and timed target adjustments. */
void update_proximity_triggered_object(ObjectStatePositionObject *object, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    s32 y_limit;

    y_limit = position->y.v + 0x800000;
    object->countdown--;
    switch (object->phase) {
    case 0:
    case 3:
        if (distance_exceeds(0x3FFFFF, view_reference_entity.x.v - position->x.v) != 0 ||
            service_script_controller() == 0 || check_town_target_and_callback(object) == 0) {
            return;
        }
        SD_Call(0x50B);
        object->countdown = 32;
        object->phase++;
        return;
    case 1:
        if (view_reference_entity.y.v < y_limit) {
            view_reference_entity.y.v += WORLD_UNITS(4);
        }
        mesh_sprite->rotation[2] -= 32;
        break;
    case 2:
    case 5:
        if (service_script_controller() != 0 && check_town_target_and_callback(object) != 0) {
            return;
        }
        object->phase = (object->phase + 1) % 6;
        return;
    case 4:
        mesh_sprite->rotation[2] += 32;
        break;
    default:
        return;
    }
    if (object->countdown > 0) {
        return;
    }
    object->phase++;
}

