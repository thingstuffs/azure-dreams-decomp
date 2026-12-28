#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"


/* Forward values for code 0x1E, otherwise call the fallback handler. */
void *select_gift_response_or_fallback(SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *response;

    if (person_id != TOWN_PERSON_ISSAC) {
        response = select_response_by_tt_pad80();
    } else {
        response = give_gift_once_and_select_response(set, entry_index, 0x1E);
    }
    return response;
}
