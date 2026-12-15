#include "common.h"
#include "shared/game_work.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"
#include "town/scene/map_scene_data.h"

/* Copy nonzero 16-bit values from the source into the destination rectangle. */
void blit_nonzero_u16_rectangle(u16 *source, TownBlitRect *rect) {
    s32 col;
    s32 row;
    s32 dst_index;
    u16 *dst_base;
    MapGrid *map;
    GameWork *work;
    u16 *src_cursor;

    src_cursor = source;
    work = town_scene_root->unk_24->game_work;
    map = &work->map;
    dst_base = work->map.cells;
    for (row = 0; row < rect->height; row++) {
        for (col = 0; col < rect->width; col++) {
            dst_index = rect->origin.x + col + ((rect->origin.y + row) << map->shiftX);
            if (*src_cursor != 0) {
                dst_base[dst_index] = *src_cursor;
            }
            src_cursor++;
        }
    }
}
