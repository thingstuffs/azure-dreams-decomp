/* The memory that takes one frame's drawing packets. */
#include "common.h"
#include "engine/entity.h"
#include "slus/data.h"

/* Return nonzero when the packet cursor is past the limit for the current draw buffer. */
s32 is_frame_packet_arena_overflowed(const u8 *cursor)
{
    const u8 **limit = &frame_packet_limit_pointers[0];

    if (g_game_work.draw_buffer != upper_draw_context) {
        limit = &frame_packet_limit_pointers[1];
    }
    return *limit < cursor;
}
