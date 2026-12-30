#include "common.h"
#include "engine/menu.h"
#include "engine/item.h"
#include "slus/data.h"

/* Returns the icon of an item, found by its category and record number. Most users read it as drawing commands
 * (SpritePartCommand), but build_item_icon_and_name_widget copies it as plain texture parts (SpritePartTexture). */
void *get_item_icon(s32 category_index, s32 record_index) {
    return display_icon_commands[(&itemCategoryTable[category_index])->record_format == 0
                                     ? itemCategoryTable[category_index].records.full[record_index].icon_index
                                     : itemCategoryTable[category_index].records.brief[record_index].icon_index];
}
