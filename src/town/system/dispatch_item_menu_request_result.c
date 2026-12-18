#include "common.h"
#include "town/shop/item.h"
#include "town.h"
#include "town/shop/item_menu_actions.h"

/* Dispatch the request's payload according to its result code. */
void dispatch_item_menu_request_result(ItemMenuInput *request) {
    s32 result_code;

    result_code = invoke_item_menu_object_callback(request->object, request->callback_arg);
    if (result_code == 1) {
        set_item_menu_secondary_handler(request->owner);
        return;
    }
    if (result_code == 2) {
        set_item_menu_release_callback(request->owner);
        return;
    }
}
