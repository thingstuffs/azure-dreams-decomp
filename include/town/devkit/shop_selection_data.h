#ifndef TOWN_DEVKIT_SHOP_SELECTION_DATA_H
#define TOWN_DEVKIT_SHOP_SELECTION_DATA_H

#include "common.h"

/* Each of the four entries in a row has a value followed by the step
 * flags checked by set_entry_bit_flag. */
typedef struct DevkitShopEntry {
    s32 value;
    s32 step_flags;
} DevkitShopEntry;

typedef struct DevkitShopRow {
    DevkitShopEntry entries[4];
} DevkitShopRow;

extern DevkitShopRow devkit_shop_rows[];
/* Shop lists: the selection picks an index byte, the index picks a value. */
extern s32 devkit_shop_current_values[];
extern s8 devkit_shop_current_indices[];
extern s32 devkit_shop_second_values[];
extern s8 devkit_shop_second_indices[];
extern s32 devkit_shop_third_values[];
extern s8 devkit_shop_third_indices[];
extern s32 devkit_shop_selected_values[];
extern u8 devkit_shop_selected_indices[];

/* Current shop selection word at 0x80701DC8. */
extern s32 devkit_shop_selection;

/* Selected shop row, the word before it. */
extern s32 devkit_selected_shop_row;

/* While this flag is set the row does not advance. It is the target flag of the first pair of propagation_flag_pairs.
 * Each program has its own. */
extern u16 row_advance_guard_flag_id[];
/* Lists of the flags that a row needs, each ending with zero. Each program has its own. */
extern s16 *row_requirement_flag_lists[];
extern char devkit_shop_report_value_format[];
extern char devkit_shop_report_kind_label[];
extern char devkit_shop_report_mode_label[];
extern char sno_label[];
extern s32 devkit_shop_row_second_values[];

#endif
