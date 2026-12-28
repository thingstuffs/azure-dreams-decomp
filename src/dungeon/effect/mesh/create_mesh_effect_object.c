#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "engine/node.h"
#include "slus/tile_key_pair_count_data.h"
#include "slus/owned_800448BC.h"

/* Creates the object that draws the visible tile quads, points the tile records at its body and empties them. */
void create_mesh_effect_object(void)
{
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0);
    /* BYTES: The routine returns nothing, where the other draw callbacks return zero; returning zero adds an instruction. */
    register_node(object, (s32 (*)())build_visible_tile_quads);
    tile_coordinate_records = NODE_BODY(object);
    tile_coordinate_records->tile_x = 0;
    tile_key_pair_count = 0;
}
