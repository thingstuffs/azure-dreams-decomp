#ifndef TOWN_DEVKIT_SHOP_SELECTION_DATA_H
#define TOWN_DEVKIT_SHOP_SELECTION_DATA_H

#include "common.h"

/* Each of the four entries in a row has a value followed by the step
 * flags checked by set_entry_bit_flag. Rows start at page offset 0x1E28. */
typedef struct DevkitShopEntry {
    s32 value;
    s32 step_flags;
} DevkitShopEntry;

typedef struct DevkitShopRow {
    DevkitShopEntry entries[4];
} DevkitShopRow;

/* Three consecutive lookup tables at page offset 0x1F88. */
typedef struct DevkitShopChoices {
    s32 values[3];
    s8 indices[4];
} DevkitShopChoices;

/* A scene list row has two steps; the flag word of a step comes before its value. */
typedef struct DevkitSceneStep {
    s32 flags;
    s32 value;
} DevkitSceneStep;

typedef struct DevkitSceneRow {
    DevkitSceneStep steps[2];
} DevkitSceneRow;

extern u8 devkit_globals_page[];

/* Current shop selection word at 0x80701DC8. */
extern s32 devkit_shop_selection;

/* Selected shop row, the word before it. */
extern s32 devkit_selected_shop_row;

extern u16 devkit_shop_advance_guard_flag[];
extern s16 *devkit_shop_flag_list_pointers[];
extern char devkit_shop_report_value_format[];
extern char devkit_shop_report_kind_label[];
extern char devkit_shop_report_mode_label[];
extern char sno_label[];
extern DevkitSceneRow D_80700734[];
extern u8 D_80700670[];
#endif
