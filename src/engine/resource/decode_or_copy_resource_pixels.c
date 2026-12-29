#include "sdk/libc.h"
#include "common.h"
#include "engine/resource.h"

enum { PIXEL_HIGH_MASK = 0xF0 };
enum { PIXEL_LOW_MASK = 0xF };

/* Copies raw bytes or decodes nibble RLE in linear or column order. */
u8 *decode_or_copy_resource_pixels(u8 *src_start, u8 *dst_start)
{
    u8 *dst;
    u8 *first_row_end;
    u8 *dst_end;
    u8 *dst_byte;
    s32 header_or_stride;
    s32 size;
    s32 remaining;
    s32 dst_high;
    s32 src_low;
    s32 nibble;
    s32 high_nibble;
    u8 repeat_nibble;
    s32 saved_byte;
    u8 old_dst_byte;
    u8 repeat_high;
    u32 packed;

    dst = dst_start;
    dst_high = 0;
    dst_start = dst;
    header_or_stride = *src_start++;
    if (header_or_stride & 1) {
        for (;;) {
            packed = *src_start++;
            if ((packed & PIXEL_HIGH_MASK) == 0) {
                remaining = (packed & 0xFF) * 2;
                if ((packed & 0xFF) == 0) {
                    goto return_linear_end;
                }
                src_low = 0;
                while (remaining > 0) {
                    if (src_low == 0) {
                        packed = *src_start++;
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
                    remaining--;
                    dst_high ^= 1;
                }
            } else {
                remaining = packed >> 4;
                nibble = packed & PIXEL_LOW_MASK;
                packed = nibble;
                while (remaining >= 0) {
                    if (dst_high == 0) {
                        *dst = packed;
                    } else {
                        *dst |= nibble << 4;
                        dst++;
                    }
                    remaining--;
                    dst_high ^= 1;
                }
            }
        }
return_linear_end:
        return dst + 1;
    }
    if (header_or_stride != 0) {
        header_or_stride = header_or_stride >> 1;
        size = src_start[0] + (src_start[1] << 8);
        src_start += 2;
        first_row_end = dst + header_or_stride;
        dst_end = dst + size;
        for (;;) {
            packed = *src_start++;
            if ((packed & PIXEL_HIGH_MASK) == 0) {
                remaining = packed * 2;
                src_low = 0;
                while (remaining > 0) {
                    if (src_low == 0) {
                        packed = *src_start++;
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
                            dst_start++;
                            if (dst_start >= first_row_end) {
                                return dst_end;
                            }
                        }
                        dst = dst_start;
                    }
                    remaining--;
                }
            } else {
                remaining = packed >> 4;
                nibble = packed & PIXEL_LOW_MASK;
                repeat_nibble = nibble;
                while (remaining >= 0) {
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
                            dst_start++;
                            if (dst_start >= first_row_end) {
                                return dst_end;
                            }
                        }
                        dst = dst_start;
                    }
                    remaining--;
                }
            }
            if (dst + header_or_stride < dst_end)
                continue;
            if (dst_high == 0)
                continue;
            if (dst_start + 1 < first_row_end)
                continue;
            return dst_end;
        }
    }
    size = src_start[0] + (src_start[1] << 8);
    memcpy(dst, src_start + 2, size);
    return dst + size;
}
