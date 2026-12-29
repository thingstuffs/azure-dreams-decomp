#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"


/* Try the one-time gift for Issac. For everyone else choose the response by Ftt_pad80. */
u8 *select_gift_response_or_fallback(SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *response;

    if (person_id != TOWN_PERSON_ISSAC) {
        response = select_response_by_tt_pad80();
    } else {
        response = give_gift_once_and_select_response(set, entry_index, 0x1E);
    }
    return response;
}
