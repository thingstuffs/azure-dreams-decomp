#include "common.h"
#include "shared/game_work.h"
#include "engine/effect.h"
#include "engine/resource_type_list_layouts_data.h"

/* Bind the map's geometry blocks and relocate the packed face-list address words. */
void relocate_resource_type_lists(u8 *data_base, s16 type_index)
{
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;
    u8 **entry;
    s32 i;

    map->cell_faces = (struct LitMeshFace **)(data_base + resource_type_list_layouts[type_index]->cell_faces_word * 4);
    /* Until here the words are distances in bytes from the start of the block. */
    entry = (u8 **)map->cell_faces;
    for (i = resource_type_list_layouts[type_index]->face_list_count; i > 0; i--) {
        *entry++ += (u32)data_base;
    }
    map->vertices = (MapVertex *)(data_base + resource_type_list_layouts[type_index]->vertices_word * 4);
    map->surface_planes = (SVECTOR *)(data_base + resource_type_list_layouts[type_index]->surface_planes_word * 4);
    map->tile_kind_flags = data_base + resource_type_list_layouts[type_index]->tile_kind_flags_word * 4;
}
