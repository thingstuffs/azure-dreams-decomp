#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene.h"
/*
 * Sets the request's entry_flag when F_niko_selro_asa is set, then forwards the request and
 * parameter to process_checked_entry.
 */
s32 process_niko_selro_asa_request(SceneObjectSet *request, s32 parameter)
{
    if (get_script_flag_mask(F_niko_selro_asa) != 0) set_script_flag_bit(request->entry_flag);
    return process_checked_entry(request, parameter);
}
