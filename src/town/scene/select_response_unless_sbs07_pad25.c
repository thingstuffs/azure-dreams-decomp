#include "town/scene/library_scene_data.h"
#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

extern ScenePositionEntry D_80018B18;
#include "town/data.h"

/* While script flag F_sbs07_pad25 is clear, apply the fixed entry position to the slot; once it is set,
 * return the fixed response D_8001C59A. */
void *select_response_unless_sbs07_pad25(TownObjectSet *slot, s32 unused, s32 context) {
    if (get_script_flag_mask(F_sbs07_pad25) == 0) {
        return (void *)apply_entry_position(&D_80018B18, &library_lookup_context, slot, context);
    }
    return D_8001C59A;
}
