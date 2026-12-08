#include "common.h"
#include "shared/vector.h"
#include "town/map/surface_queries.h"
#include "sdk/libc.h"

#include "town/scene/corrected_probe_samples_data.h"
struct TownVec;
typedef struct { IntVector3 work; s32 unused[3]; struct TownVec *item; } WorkArea;

extern s32 find_min_qualifying_plane_height_at(); /* Unprototyped: two or three arguments; the third register argument is ignored. */

/* Selects the item with the smallest corrected probe value across the offsets. */
s16 select_lowest_corrected_probe(IntVector3 *origin, Vec4i *items, s32 count, struct TownVec **best_item,
                  u16 best_value, struct TownVec *initial_item)
{
    WorkArea probe;
    struct TownVec *seed_item;
    Vec4i *offset;
    s32 trunc_bias;
    s32 item_index;
    s32 radius;
    s32 value;
    s32 offset_x;
    s32 offset_y;
    s32 adjusted_z;
    s32 neg_x;
    s32 neg_y;
    s32 product_x;
    s32 correction;
    s32 min_value;
    s16 *coeffs;
    s32 coeff_x;
    s32 coeff_y;

    seed_item = initial_item;
    min_value = best_value;
    item_index = 0;
    *best_item = seed_item;
    if (count > 0) {
        trunc_bias = 0xFFFF;
        offset = items;
loop:
        if (sign_of_q12_dot_product((s32)(items), item_index, (s16 *)seed_item) >= 0) {
            probe.work.x = origin->x + offset->x;
            probe.work.y = origin->y + offset->y;
            radius = abs(offset->x);
            offset_y = offset->y;
            offset_y = abs(offset_y);
            if (radius < offset_y)
                radius = offset_y;
            probe.work.z = origin->z - (radius * 2);
            find_min_qualifying_plane_height_at(&probe.work, &probe.item, radius);
            if (sign_of_q12_dot_product((s32)(items), item_index, (s16 *)probe.item) < 0) {
                coeffs = (s16 *)probe.item;
                offset_x = offset->x;
                neg_x = -offset_x;
                coeff_x = coeffs[0];
                if (neg_x < 0)
                    neg_x += trunc_bias;
                product_x = coeff_x * (neg_x >> 16);
                coeff_y = coeffs[1];
                neg_y = -offset->y;
                if (neg_y < 0)
                    neg_y += trunc_bias;
                {
                    s32 dot_xy;
                    dot_xy = product_x + coeff_y * (neg_y >> 16);
                    correction = dot_xy / coeffs[2];
                }
            } else {
                correction = 0;
            }
            do {
                do {
                    do {
                        s32 probe_z;
                        probe_z = origin->z;
                        probe_z += offset->z;
                        probe_z += correction << 16;
                        probe.work.z = probe_z;
                        value = find_min_qualifying_plane_height_at(&probe.work, &probe.item);
                    } while (0);
                } while (0);
            } while (0);
            if ((s16)value != 0x7FFF) {
                adjusted_z = offset->z;
                if (adjusted_z < 0)
                    adjusted_z += trunc_bias;
                adjusted_z >>= 16;
                adjusted_z += correction;
                value -= adjusted_z;
            }
            if ((value << 16) < (min_value << 16)) {
                struct TownVec *selected_item;
                selected_item = probe.item;
                min_value = value;
                *best_item = selected_item;
            }
        }
        item_index++;
        offset++;
        if (item_index < count)
            goto loop;
    }
    return (s16)min_value;
}
