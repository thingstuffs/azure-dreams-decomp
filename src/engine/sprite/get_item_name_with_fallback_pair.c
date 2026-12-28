#include "common.h"
#include "engine/sprite.h"

#include "engine/item.h"
#include "slus/data.h"
#include "town/map.h"


/* Choose the fallback pair and submit the item name. */
void submit_item_description_by_building_slots(struct DungeonItemEntry *item)
{
    int check_result = check_required_building_slots();
    char **selected_array;

    if (check_result) {
        selected_array = item_text_checked_fallback_pair;
    } else {
        selected_array = item_text_default_fallback_pair;
    }

    submit_item_description_or_fallback(item, selected_array);
}
