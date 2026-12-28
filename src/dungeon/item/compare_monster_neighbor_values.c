#include "common.h"
#include "dungeon/item.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/direction.h"

/* Tests whether distinct neighboring positions share a lookup value or pass the relation check. */
s16 are_tiles_adjacent_no_cross_room_diagonal(s32 src_x, s32 src_y, s32 dst_x, s32 dst_y) {
    u16 src_x_bits = src_x;
    u16 src_y_bits = src_y;
    u16 dst_x_bits = dst_x;
    u16 dst_y_bits = dst_y;
    s16 relation_detail;
    s32 src_value;
    s32 query_x;
    s32 query_y;
    s32 dst_value;
    s32 delta_x;
    s32 detail_out;
    s32 signed_dst_y;
    s32 signed_src_x;
    s32 signed_src_y;
    s32 signed_dst_x;
    s32 relation_flags;
    s32 distance_x;
    s32 allowed;
    s32 distance_y;

    signed_dst_x = (s16) dst_x;
    signed_src_x = (s16) src_x;
    delta_x = signed_dst_x - signed_src_x;
    distance_x = __builtin_abs(delta_x);
    if (distance_x < 2) {
        signed_dst_y = (s16)dst_y;
        signed_src_y = (s16)src_y;
        detail_out = signed_dst_y - signed_src_y;
        distance_y = __builtin_abs(detail_out);
        if (distance_y < 2) {
            detail_out = distance_x + distance_y;
            if (detail_out != 0) {
                query_x = src_x_bits;
                query_y = src_y_bits;
                src_value = find_active_rect_containing_point(query_x, query_y);
                query_x = dst_x_bits;
                query_y = dst_y_bits;
                dst_value = find_active_rect_containing_point(query_x, query_y);
                if ((src_value << 0x10) == (dst_value << 0x10)) {
                    return 1;
                }
                query_x = signed_src_x;
                query_y = signed_src_y;
                relation_flags = (s16)get_rounded_facing_and_rounding_flag(query_x, query_y, signed_dst_x, signed_dst_y, &relation_detail) >> DIRECTION_SHIFT;
                relation_detail = relation_flags;
                allowed = 1;
                if (!(relation_flags & 1)) {
                    return allowed;
                }
            }
        }
    }
    allowed = 0;
    return allowed;
}
