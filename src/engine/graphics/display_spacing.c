/* Display-spacing table selection and cached byte-count offsets. */
#include "common.h"

#include "slus/data.h"
#include "slus.h"
u8 indexed_byte_table_count_plus_five = 0;
u8 indexed_byte_table_double_count_plus_five = 0;

/*
 * Caches count plus five and twice count plus five, then returns the indexed byte from
 * indexed_count_byte_table.
 */
s32 select_display_spacing_table_entry(s32 index, s32 count)
{
    u8 *table;

    indexed_byte_table_count_plus_five = count + 5;
    table = indexed_count_byte_table;
    indexed_byte_table_double_count_plus_five = (count * 2) + 5;
    return table[index];
}
