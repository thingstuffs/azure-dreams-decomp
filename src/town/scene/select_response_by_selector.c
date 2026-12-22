#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene/restaurant_mode_responses.h"
#include "town/scene.h"





/* Selects a response table for four selectors, choosing alternate data for statuses -0x30 and -0x38. */
s32 *select_response_by_selector(struct TownObjectSet *unused_0, s32 unused_1, s32 selector) {
    s32 *result;
    s32 status;

    result = NULL;
    if (selector == 0x1B) {
        status = get_current_nested_record_value();
        if (status == -0x30 || (status = get_current_nested_record_value()) == -0x38) {
            result = &town_selector_27_alternate_response;
        } else {
            result = &town_selector_27_default_response;
        }
    } else if (selector == 0x2C) {
        status = get_current_nested_record_value();
        if (status == -0x30 || (status = get_current_nested_record_value()) == -0x38) {
            result = &town_selector_44_alternate_response;
        } else {
            result = &town_selector_44_default_response;
        }
    } else if (selector == 0x31) {
        status = get_current_nested_record_value();
        if (status == -0x30 || (status = get_current_nested_record_value()) == -0x38) {
            result = &town_selector_49_alternate_response;
        } else {
            result = &town_selector_49_default_response;
        }
    } else if (selector == 0x34) {
        status = get_current_nested_record_value();
        if (status == -0x30 || (status = get_current_nested_record_value()) == -0x38) {
            result = &town_selector_52_alternate_response;
        } else {
            result = &town_selector_52_default_response;
        }
    }
    return result;
}
