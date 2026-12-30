#include "common.h"
#include "dungeon/item.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/direction.h"

/* Returns 1 if the tiles are next to each other and, for a diagonal, have the same room index; else 0. */
s16 are_tiles_adjacent_no_cross_room_diagonal(s32 src_x, s32 src_y, s32 dst_x, s32 dst_y) {
    u16 src_x_bits = src_x;
    u16 src_y_bits = src_y;
    u16 dst_x_bits = dst_x;
    u16 dst_y_bits = dst_y;
    s16 flags_or_direction;
    s32 src_room;
    s32 query_x;
    s32 query_y;
    s32 dst_room;
    s32 delta_x;
    s32 delta_y;
    s32 distance_sum;
    s32 signed_dst_y;
    s32 signed_src_x;
    s32 signed_src_y;
    s32 signed_dst_x;
    s32 direction;
    s32 distance_x;
    s32 allowed;
    s32 distance_y;

    signed_dst_x = (s16)dst_x;
    signed_src_x = (s16)src_x;
    delta_x = signed_dst_x - signed_src_x;
    distance_x = __builtin_abs(delta_x);
    if (distance_x < 2) {
        signed_dst_y = (s16)dst_y;
        signed_src_y = (s16)src_y;
        delta_y = signed_dst_y - signed_src_y;
        distance_y = __builtin_abs(delta_y);
        if (distance_y < 2) {
            distance_sum = distance_x + distance_y;
            if (distance_sum != 0) {
                query_x = src_x_bits;
                query_y = src_y_bits;
                src_room = find_active_room_at_tile(query_x, query_y);
                query_x = dst_x_bits;
                query_y = dst_y_bits;
                dst_room = find_active_room_at_tile(query_x, query_y);
                if ((src_room << 16) == (dst_room << 16)) {
                    return 1;
                }
                query_x = signed_src_x;
                query_y = signed_src_y;
                direction = (s16)get_rounded_facing_and_rounding_flag(query_x, query_y, signed_dst_x, signed_dst_y,
                                                                      &flags_or_direction) >>
                            DIRECTION_SHIFT;
                flags_or_direction = direction;
                allowed = 1;
                if (!(direction & 1)) {
                    return allowed;
                }
            }
        }
    }
    allowed = 0;
    return allowed;
}
