#include "common.h"
#include "town/scene.h"


/* Forward values for code 0x1E, otherwise call the fallback handler. */
void *select_gift_response_or_fallback(s32 first_value, s32 second_value, s32 code) {
    void *response;

    if (code != 0x1E) {
        response = select_data_pointer_based_result();
    } else {
        response = select_item_gift_response(first_value, second_value, 0x1E);
    }
    return response;
}
