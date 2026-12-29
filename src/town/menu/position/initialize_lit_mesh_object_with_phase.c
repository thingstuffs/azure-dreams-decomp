#include "shared/sprite_frame_state.h"
#include "slus.h"
#include "common.h"
#include "shared/vector.h"
#include "engine/node.h"
#include "town/menu/state.h"
#include "shared/entity.h"
#include "town/map/object/clear_object_link_and_mark_complete_g01169.h"
#include "town/menu/position_callbacks_api.h"

/* Sets up a door part: draws it as the lit mesh for its part index and places it at the origin, moved by 40 in X and
 * -8 in Y. */
void initialize_door_mesh_to_follow_heading(DoorDisplayBody *door, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    s32 *mesh_indices;
    mesh_sprite->frame_entry = 0;
    mesh_sprite->frame_index = 0;
    mesh_sprite->frame_ticks = 0;
    register_node(NODE_HEADER(door), draw_linked_lit_meshes);
    position->x.v = door->origin->x.v;
    position->y.v = door->origin->y.v;
    position->z.v = door->origin->z.v;
    door->callback = &turn_door_mesh_by_negated_heading;
    mesh_indices = door_display_mesh_indices;
    mesh_sprite->mesh_index = mesh_indices[door->part_index];
    position->x.w.i += 0x28;
    position->y.w.i -= 8;
    mesh_sprite->rotation[2] = 0;
}
