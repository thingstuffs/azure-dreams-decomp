#include "common.h"
#include "engine/menu.h"
#include "engine/item.h"
#include "slus/data.h"

/* Returns the icon data selected by an item record in the given category. */
void *lookup_item_category_mapped_value(s32 category_index, s32 record_index)
{
    return (void *)(unsigned long)item_display_icon_words[(&itemCategoryTable[category_index])->record_format == 0
        ? itemCategoryTable[category_index].records.full[record_index].icon_index
        : itemCategoryTable[category_index].records.brief[record_index].icon_index];
}
