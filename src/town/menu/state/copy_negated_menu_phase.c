#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/menu/state.h"

/* Store the negated value from the source's linked data in the destination. */
void turn_door_mesh_by_negated_heading(DoorDisplayBody *door, ObjectPosition *unused_position, LitMeshSprite *mesh) {
    mesh->rotation[2] = 0 - door->owner->origin_heading;
}
