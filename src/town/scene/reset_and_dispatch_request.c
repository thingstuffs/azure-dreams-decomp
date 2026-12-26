#include "script_symbols.h"
#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Conditionally reset the subsystem, select 0xD7F, and forward the request. */
s32 reset_and_dispatch_request(SceneObjectSet *request, s32 request_data) {
    if (get_deepest_floor() >= 5) {
        set_current_entry_script_flag();
    }
    set_script_flag_bit(Ftt_pad78);
    return apply_selected_entry_values(request, request_data);
}
