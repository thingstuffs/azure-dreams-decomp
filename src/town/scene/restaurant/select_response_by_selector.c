#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene/restaurant_mode_responses.h"
#include "town/scene.h"





/* Selects a response table for four selectors, choosing alternate data for statuses -0x30 and -0x38. */
s32 *select_response_by_selector(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id) {
    s32 *result;

    result = NULL;
    if (person_id == TOWN_PERSON_COPPE) {
        if (get_current_nested_record_value() == -0x30 || get_current_nested_record_value() == -0x38) {
            result = &town_selector_27_alternate_response;
        } else {
            result = &town_selector_27_default_response;
        }
    } else if (person_id == TOWN_PERSON_DAR) {
        if (get_current_nested_record_value() == -0x30 || get_current_nested_record_value() == -0x38) {
            result = &town_selector_44_alternate_response;
        } else {
            result = &town_selector_44_default_response;
        }
    } else if (person_id == TOWN_PERSON_BET) {
        if (get_current_nested_record_value() == -0x30 || get_current_nested_record_value() == -0x38) {
            result = &town_selector_49_alternate_response;
        } else {
            result = &town_selector_49_default_response;
        }
    } else if (person_id == TOWN_PERSON_HUNTER_52) {
        if (get_current_nested_record_value() == -0x30 || get_current_nested_record_value() == -0x38) {
            result = &town_selector_52_alternate_response;
        } else {
            result = &town_selector_52_default_response;
        }
    }
    return result;
}
