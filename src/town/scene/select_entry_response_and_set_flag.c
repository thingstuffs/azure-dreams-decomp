#include "town/scene/record_actions.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "shared/object_node.h"

/* Checks prerequisites, conditionally performs an action, and returns its response. */
void *select_entry_response_and_set_flag(TownObjectSet *object, s32 action_arg) {
    void *response;

    if (get_script_flag_mask(object->entry_flag) == 0) {
        set_script_flag_bit(object->entry_flag);
        return library_first_entry_response;
    }
    if (check_callback_record_bytes(13, 5) == 0) {
        response = library_record_check_fail_response;
    } else {
        set_indexed_entry_flag(object, action_arg);
        response = library_record_check_pass_response;
    }
    return response;
}
