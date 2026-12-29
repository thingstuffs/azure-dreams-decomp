/* Lookups for the opening icons: the frame at each opening step, its drawing commands and its height. */
#include "common.h"

#include "slus/data.h"
#include "slus.h"

u8 indexed_byte_table_count_plus_five = 0;
u8 indexed_byte_table_double_count_plus_five = 0;

/*
 * Caches count plus five and twice count plus five, then returns the indexed byte from
 * opening_step_icon_ids.
 */
s32 select_opening_icon_frame(s32 index, s32 count)
{
    u8 *table;

    indexed_byte_table_count_plus_five = count + 5;
    table = opening_step_icon_ids;
    indexed_byte_table_double_count_plus_five = (count * 2) + 5;
    return table[index];
}

/* Return the drawing commands for the indexed opening icon. */
void *get_opening_icon_handler(int index)
{
    return menu_opening_icon_commands[index];
}

/* Read the opening icon's height from the byte table for menu layout. */
s32 get_opening_icon_height(s32 index) {
    return display_spacing_byte_table[index];
}
