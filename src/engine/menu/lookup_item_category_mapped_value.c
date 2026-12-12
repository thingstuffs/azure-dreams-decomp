#include "common.h"
#include "engine/menu.h"
#include "engine/item.h"
#include "slus/data.h"

/* Returns the icon data selected by an item record in the given category. */
void *lookup_item_category_mapped_value(s32 category_index, s32 record_index)
{
    return (void *)(unsigned long)item_display_icon_words[(&itemCategoryTable[category_index])->record_format == 0
        ? ((ItemRecord *)itemCategoryTable[category_index].records)[record_index].icon_index
        : ((ShortItemRecord *)itemCategoryTable[category_index].records)[record_index].icon_index];
}
