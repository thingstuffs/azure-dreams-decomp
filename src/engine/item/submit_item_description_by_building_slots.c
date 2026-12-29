#include "common.h"
#include "engine/sprite.h"

#include "engine/item.h"
#include "slus/data.h"
#include "town/map.h"


/* Choose a fallback pair based on the required building slots and submit the item description or its fallback. */
void submit_item_description_by_building_slots(struct DungeonItemEntry *item)
{
    int has_required_slots = check_required_building_slots();
    char **selected_array;

    if (has_required_slots) {
        selected_array = item_text_checked_fallback_pair;
    } else {
        selected_array = item_text_default_fallback_pair;
    }

    submit_item_description_or_fallback(item, selected_array);
}
