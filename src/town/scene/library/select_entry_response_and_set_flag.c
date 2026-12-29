#include "shared/item_ids.h"
#include "town/scene/record_actions.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "shared/object_node.h"

/* Greets on the first library visit and sets the set's flag; later, sets the row's flag and returns the pass response
 * only if Eye Glasses are held. */
void *select_entry_response_and_set_flag(SceneObjectSet *set, s32 entry_index) {
    void *response;

    if (get_script_flag_mask(set->entry_flag) == 0) {
        set_script_flag_bit(set->entry_flag);
        return library_first_entry_response;
    }
    if (is_held_item(ITEM_KIND_TOWN_ITEM, ITEM_EYE_GLASSES) == 0) {
        response = library_eyeglasses_missing_response;
    } else {
        set_indexed_entry_flag(set, entry_index);
        response = library_eyeglasses_held_response;
    }
    return response;
}
