#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/shop/state.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"
#include "town/data.h"
#include "town/scene/entry_flag_queries.h"


/* Post the entry's code when the gates allow it and return the handler's result; otherwise check slot 0 and return the id. */
s32 post_entry_gates_allow_handler(s32 id) {
    if (test_linked_flag_80700c7c(devkit_scene_flag_pairs[0][1]) == 0 && test_linked_flag_80700c7c(0x107) != 0 && func_80700928(id) != 0) {
        set_indexed_flag(devkit_gated_entry_codes[id].code);
        clear_indexed_flag(0x107);
        return func_80700A78();
    }
    post_slot_ready_code(id, 0);
    return id;
}
