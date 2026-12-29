#include "common.h"
#include "engine/text.h"
#include "slus/text_pattern_data.h"

/* Fill from the first zero byte with overlapping patterns; return whether a zero was found. */
s32 fill_string_tail_and_detect_zero(u8 *buffer, s32 pair_count)
{
    s32 offset;
    s32 found_zero;
    s32 end_offset;

    found_zero = 0;
    end_offset = pair_count << 1;
    offset = found_zero;
    if (end_offset >= 0) {
        do {
            if (buffer[offset] == 0) {
                s32 fill_end = end_offset;
                found_zero = 1;
                if (offset < fill_end) {
                    do {
                        __builtin_memcpy(buffer + offset, string_tail_fill_pattern, 3);
                        offset += TEXT_CELL_BYTES;
                    } while (offset < fill_end);
                    found_zero = 1;
                }
            }
            offset++;
            end_offset = pair_count << 1;
        } while (end_offset >= offset);
    }
    return found_zero;
}
