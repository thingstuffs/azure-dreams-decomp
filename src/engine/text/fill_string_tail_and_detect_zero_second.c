#include "common.h"
#include "engine/text.h"
#include "sdk/libc.h"
#include "slus/text_pattern_data.h"

/* Fills a field, appends two pattern bytes, and returns the appended position. */
char *fill_wide_string_tail(char *dst, s32 field_width) {
    char *field_end = dst;

    fill_string_tail_and_detect_zero(dst, field_width);
    field_end = field_end + (field_width << 1);
    strncpy(field_end, string_tail_fill_pattern, TEXT_CELL_BYTES);
    return field_end;
}
