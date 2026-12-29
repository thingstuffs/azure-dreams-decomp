#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/menu/state.h"

/* Set the mesh's Z rotation to the negative of the door's current opening angle. */
void turn_door_mesh_by_negated_heading(DoorDisplayBody *door, ObjectPosition *unused_position, LitMeshSprite *mesh) {
    mesh->rotation[2] = 0 - door->owner->origin_heading;
}
