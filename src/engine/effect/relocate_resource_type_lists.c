#include "common.h"
#include "shared/game_work.h"
#include "engine/effect.h"
#include "engine/resource_type_list_layouts_data.h"

/* Bind the map's geometry blocks and relocate the packed face-list address words. */
void relocate_resource_type_lists(u8 *data_base, s16 type_index)
{
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;
    u32 *entry;
    u32 *list;
    s32 i;

    list = (u32 *)(data_base + resource_type_list_layouts[type_index]->off8 * 4);
    map->cell_faces = (void **)list;
    entry = list;
    for (i = resource_type_list_layouts[type_index]->relocation_count; i > 0; i--) {
        *entry++ += (u32)data_base;
    }
    map->vertices = data_base + resource_type_list_layouts[type_index]->offA * 4;
    map->surface_planes = data_base + resource_type_list_layouts[type_index]->offC * 4;
    map->tile_kind_flags = data_base + resource_type_list_layouts[type_index]->offE * 4;
}
