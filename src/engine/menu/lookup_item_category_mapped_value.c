#include "common.h"
#include "engine/menu.h"
#include "engine/item.h"
#include "slus/data.h"

/*
 * The item category's record format selects twelve- or twenty-byte records. The selected record's
 * signed halfword at offset two indexes item_display_icon_words.
 */
typedef struct S_8004A658_RecA { s16 f0; s16 f1; s16 pad[4]; } S_8004A658_RecA;   /* 12-byte record, kind != 0 */
typedef struct S_8004A658_RecB { s16 f0; s16 f1; s16 pad[8]; } S_8004A658_RecB;   /* 20-byte record, kind == 0 */

/* Returns the icon data selected by an item record in the given category. */
void *lookup_item_category_mapped_value(s32 category_index, s32 record_index)
{
    return (void *)(unsigned long)item_display_icon_words[(&itemCategoryTable[category_index])->record_format == 0
        ? ((S_8004A658_RecB *)(&itemCategoryTable[category_index])->records)[record_index].f1
        : ((S_8004A658_RecA *)(&itemCategoryTable[category_index])->records)[record_index].f1];
}
