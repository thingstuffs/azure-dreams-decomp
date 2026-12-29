#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"

/* Clear F_sbs11_pad27, look up the theater response and set the object's entry flag before returning the response. */
void *clear_sbs11_pad27_and_get_response(SceneObjectSet *set, s32 unused, s32 lookup_key) {
    clear_script_flag_bit(F_sbs11_pad27);
    return lookup_entry_value_and_set_flag(scene_operation_5be_entries, set, lookup_key);
}
