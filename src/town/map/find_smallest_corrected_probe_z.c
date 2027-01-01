#include "common.h"
#include "shared/vector.h"
#include "town/map/surface_queries.h"
#include "sdk/libc.h"

#include "town/scene/corrected_probe_samples_data.h"
#include "town/scene/motion/offset_queries.h"

typedef struct {
    TownPositionQueryScratch work;
    SVECTOR *normal;
} WorkArea;

#include "town/map.h"

/* Returns the smallest corrected surface Z over the probe offsets that pass the first plane's direction test, or
 * best_value if none is smaller, and stores that Z's plane. */
s16 find_smallest_corrected_probe_z(IntVector3 *origin, TownProbeSample *offsets, s32 count, SVECTOR **best_plane,
                                    s32 best_value, SVECTOR *initial_plane) {
    WorkArea probe;
    s32 item_index;
    s32 radius;
    s16 probe_height;
    s32 correction;
    s16 min_value;

    min_value = best_value;
    *best_plane = initial_plane;
    for (item_index = 0; item_index < count; item_index++) {
        if (sign_of_q12_dot_product(offsets, item_index, initial_plane) >= 0) {
            probe.work.position.x = origin->x + offsets[item_index].x;
            probe.work.position.y = origin->y + offsets[item_index].y;
            radius = abs(offsets[item_index].x);
            if (radius < abs(offsets[item_index].y)) {
                radius = abs(offsets[item_index].y);
            }
            probe.work.position.z = origin->z - (radius * 2);
            find_min_qualifying_plane_height_at(&probe.work.position, &probe.normal);
            if (sign_of_q12_dot_product(offsets, item_index, probe.normal) < 0) {
                correction = (probe.normal->vx * (-offsets[item_index].x / 0x10000) +
                              probe.normal->vy * (-offsets[item_index].y / 0x10000)) /
                             probe.normal->vz;
            } else {
                correction = 0;
            }
            probe.work.position.z = origin->z + offsets[item_index].z + (correction << 16);
            probe_height = find_min_qualifying_plane_height_at(&probe.work.position, &probe.normal);
            if (probe_height != 0x7FFF) {
                probe_height -= offsets[item_index].z / 0x10000 + correction;
            }
            if (probe_height < min_value) {
                min_value = probe_height;
                *best_plane = probe.normal;
            }
        }
    }
    return min_value;
}
