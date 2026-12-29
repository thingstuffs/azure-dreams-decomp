#include "sdk/libc.h"
#include "common.h"
#include "engine/resource.h"

enum { PIXEL_HIGH_MASK = 0xF0 };
enum { PIXEL_LOW_MASK = 0xF };

/* A zero length byte ends the linear pixel run stream. */
enum LinearPixelMarker {
    PIXEL_LINEAR_END = 0, /* Stop decoding linear runs and return the byte after the destination cursor */
};

/* Copies raw bytes or decodes nibble RLE in linear or column order. */
u8 *decode_or_copy_resource_pixels(u8 *src_cursor, u8 *column_start)
{
    u8 *dst;
    u8 *first_row_end;
    u8 *dst_end;
    u8 *dst_byte;
    s32 header_or_stride;
    s32 size;
    s32 run_counter;
    s32 dst_high;
    s32 src_low;
    s32 nibble;
    s32 high_nibble;
    u8 repeat_nibble;
    s32 saved_byte;
    u8 old_dst_byte;
    u8 repeat_high;
    u32 packed;

    dst = column_start;
    dst_high = 0;
    column_start = dst;
    header_or_stride = *src_cursor++;
    if (header_or_stride & 1) {
        for (;;) {
            packed = *src_cursor++;
            if ((packed & PIXEL_HIGH_MASK) == 0) {
                run_counter = (packed & 0xFF) * 2;
                if ((packed & 0xFF) == PIXEL_LINEAR_END) {
                    goto return_linear_end;
                }
                src_low = 0;
                while (run_counter > 0) {
                    if (src_low == 0) {
                        packed = *src_cursor++;
                    }
                    dst_byte = dst;
                    if (dst_high == 0) {
                        *dst = src_low ? packed & PIXEL_LOW_MASK : packed >> 4;
                    } else {
                        saved_byte = *dst;
                        dst++;
                        high_nibble = src_low ? (packed << 4) & 0xF0 : packed & 0xF0;
                        *dst_byte = saved_byte | high_nibble;
                    }
                    src_low ^= 1;
                    run_counter--;
                    dst_high ^= 1;
                }
            } else {
                run_counter = packed >> 4;
                nibble = packed & PIXEL_LOW_MASK;
                packed = nibble;
                while (run_counter >= 0) {
                    if (dst_high == 0) {
                        *dst = packed;
                    } else {
                        *dst |= nibble << 4;
                        dst++;
                    }
                    run_counter--;
                    dst_high ^= 1;
                }
            }
        }
return_linear_end:
        return dst + 1;
    }
    if (header_or_stride != 0) {
        header_or_stride = header_or_stride >> 1;
        size = src_cursor[0] + (src_cursor[1] << 8);
        src_cursor += 2;
        first_row_end = dst + header_or_stride;
        dst_end = dst + size;
        for (;;) {
            packed = *src_cursor++;
            if ((packed & PIXEL_HIGH_MASK) == 0) {
                run_counter = packed * 2;
                src_low = 0;
                while (run_counter > 0) {
                    if (src_low == 0) {
                        packed = *src_cursor++;
                    }
                    if (dst_high == 0) {
                        nibble = packed & PIXEL_LOW_MASK;
                        if (src_low == 0) {
                            nibble = packed >> 4;
                        }
                        *dst = nibble;
                    } else {
                        old_dst_byte = *dst;
                        if (src_low != 0) {
                            nibble = (packed << 4) & PIXEL_HIGH_MASK;
                            *dst = old_dst_byte | nibble;
                        } else {
                            nibble = packed & PIXEL_HIGH_MASK;
                            *dst = old_dst_byte | nibble;
                        }
                    }
                    dst += header_or_stride;
                    src_low ^= 1;
                    if (dst >= dst_end) {
                        dst_high ^= 1;
                        if (dst_high == 0) {
                            column_start++;
                            if (column_start >= first_row_end) {
                                return dst_end;
                            }
                        }
                        dst = column_start;
                    }
                    run_counter--;
                }
            } else {
                run_counter = packed >> 4;
                nibble = packed & PIXEL_LOW_MASK;
                repeat_nibble = nibble;
                while (run_counter >= 0) {
                    repeat_high = nibble;
                    repeat_high <<= 4;
                    if (dst_high == 0) {
                        *dst = repeat_nibble;
                    } else {
                        *dst |= repeat_high;
                    }
                    dst += header_or_stride;
                    if (dst >= dst_end) {
                        dst_high ^= 1;
                        if (dst_high == 0) {
                            column_start++;
                            if (column_start >= first_row_end) {
                                return dst_end;
                            }
                        }
                        dst = column_start;
                    }
                    run_counter--;
                }
            }
            if (dst + header_or_stride < dst_end)
                continue;
            if (dst_high == 0)
                continue;
            if (column_start + 1 < first_row_end)
                continue;
            return dst_end;
        }
    }
    size = src_cursor[0] + (src_cursor[1] << 8);
    memcpy(dst, src_cursor + 2, size);
    return dst + size;
}
