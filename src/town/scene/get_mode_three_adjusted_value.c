#include "town/devkit/state.h"
#include "town/scene/data_access.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Return the selected table value plus the global offset after mode-three calls. */
s32 get_mode_three_adjusted_value(void) {
    s32 entry_index;
    s32 entry_value;

    entry_index = scene_captured_value;
    entry_value = scene_mode_three_entry_offsets[entry_index * 8];
    set_flag_entry_has_bit(entry_index, 3);
    print_scene_sequence_number_sno(3);
    return entry_value + overlay_work_state.unk_00;
}

/* MECHANISM: Named overlay globals force the retail hi/lo address forms.
   The table is word-indexed by index*8, emitting the byte stride sll 5.
   Holding the table value across both calls naturally allocates only s0. */
