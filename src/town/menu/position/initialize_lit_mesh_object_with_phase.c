#include "shared/sprite_frame_state.h"
#include "slus.h"
#include "common.h"
#include "shared/vector.h"
#include "engine/node.h"
#include "town/menu/state.h"
#include "shared/entity.h"
#include "town/map/object/clear_object_link_and_mark_complete_g01169.h"
#include "town/menu/position_callbacks_api.h"

/* Initialize object state and copy its position with an offset. */
void initialize_lit_mesh_object_with_phase(DoorDisplayBody *door, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    s32 *value_table;
    mesh_sprite->frame_entry = 0;
    mesh_sprite->frame_index = 0;
    mesh_sprite->frame_ticks = 0;
    register_node(NODE_HEADER(door), draw_linked_lit_meshes);
    position->x.v = door->origin->x.v;
    position->y.v = door->origin->y.v;
    position->z.v = door->origin->z.v;
    door->callback = &copy_negated_menu_phase;
    value_table = door_display_mesh_indices;
    mesh_sprite->mesh_index = value_table[door->part_index];
    position->x.w.i += 0x28;
    position->y.w.i -= 8;
    mesh_sprite->rotation[2] = 0;
}
