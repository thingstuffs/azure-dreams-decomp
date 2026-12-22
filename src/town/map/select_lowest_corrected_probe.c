#include "common.h"
#include "shared/vector.h"
#include "town/map/surface_queries.h"
#include "sdk/libc.h"

#include "town/scene/corrected_probe_samples_data.h"
typedef struct { IntVector3 work; s32 unused[3]; TownMapVector *item; } WorkArea;

extern s16 find_min_qualifying_plane_height_at(); /* Unprototyped: two or three arguments; the third register argument is ignored. */

/* Selects the item with the smallest corrected probe value across the offsets. */
s16 select_lowest_corrected_probe(IntVector3 *origin, TownProbeSample *items, s32 count, TownMapVector **best_item,
                  s32 best_value, TownMapVector *initial_item)
{
    WorkArea probe;
    s32 item_index;
    s32 radius;
    s16 value;
    s32 correction;
    s16 min_value;

    min_value = best_value;
    *best_item = initial_item;
    for (item_index = 0; item_index < count; item_index++) {
        if (sign_of_q12_dot_product((s32)(items), item_index, initial_item) >= 0) {
            probe.work.x = origin->x + items[item_index].x;
            probe.work.y = origin->y + items[item_index].y;
            radius = abs(items[item_index].x);
            if (radius < abs(items[item_index].y)) {
                radius = abs(items[item_index].y);
            }
            probe.work.z = origin->z - (radius * 2);
            find_min_qualifying_plane_height_at(&probe.work, &probe.item, radius);
            if (sign_of_q12_dot_product((s32)(items), item_index, probe.item) < 0) {
                correction = (probe.item->x * (-items[item_index].x / 0x10000) +
                              probe.item->y * (-items[item_index].y / 0x10000)) /
                             probe.item->z;
            } else {
                correction = 0;
            }
            probe.work.z = origin->z + items[item_index].z + (correction << 16);
            value = find_min_qualifying_plane_height_at(&probe.work, &probe.item);
            if (value != 0x7FFF) {
                value -= items[item_index].z / 0x10000 + correction;
            }
            if (value < min_value) {
                min_value = value;
                *best_item = probe.item;
            }
        }
    }
    return min_value;
}
