#include "common.h"
#include "shared/item_menu.h"
#include "engine/texture.h"

/* Point each part at the same display vector. */
void set_menu_part_vectors(ItemMenuPart **entries, ItemMenuDisplayPosition *position, s32 count)
{
    s32 index;

    for (index = 0; index < count; index++) {
        entries[index]->vector = position;
    }
}
