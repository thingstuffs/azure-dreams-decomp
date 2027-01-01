#include "shared/sprite_frame_state.h"
#include "common.h"

#include "shared/entity_objects.h"
#include "slus.h"
#include "engine/script.h"
#include "town/minigame.h"
#include "town/minigame/object.h"
#include "town/person.h"

#define PROXIMITY_RELEASE_RETURN 5

/* Returns whether the absolute signed distance exceeds the supplied limit. */
static __inline__ s16 distance_exceeds(s32 limit, s32 distance) {
    return limit < __builtin_abs(distance);
}

static s32 state;

/* When the player interacts with the object and a script or map change is pending, turns its mesh and moves the
 * player toward a Y limit; next time turns it back. */
void update_turning_mesh_and_move_player(TurningMeshBody *object, ObjectPosition *position,
                                         LitMeshSprite *mesh_sprite) {
    s32 y_limit;

    y_limit = position->y.v + 0x800000;
    object->countdown--;
    switch (object->phase) {
    case TURNING_MESH_REFRESH_AND_WAIT:
    case TURNING_MESH_WAIT_RETURN:
        if (distance_exceeds(0x3FFFFF, view_reference_entity.x.v - position->x.v) != 0 ||
            is_runtime_script_or_map_change_pending() == 0 || check_town_target_and_callback(object) == 0) {
            return;
        }
        SD_Call(AUDIO_PUSH);
        object->countdown = 32;
        object->phase++;
        return;
    case TURNING_MESH_TURN_NEGATIVE:
        if (view_reference_entity.y.v < y_limit) {
            view_reference_entity.y.v += WORLD_UNITS(4);
        }
        mesh_sprite->rotation[2] -= 32;
        break;
    case TURNING_MESH_WAIT_RELEASE:
    case PROXIMITY_RELEASE_RETURN:
        if (is_runtime_script_or_map_change_pending() != 0 && check_town_target_and_callback(object) != 0) {
            return;
        }
        object->phase = (object->phase + 1) % TURNING_MESH_PHASES;
        return;
    case TURNING_MESH_TURN_POSITIVE:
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
