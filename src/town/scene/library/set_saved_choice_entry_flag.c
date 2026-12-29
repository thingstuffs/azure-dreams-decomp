#include "town/scene/hooks.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene.h"

#include "town/scene/state_data.h"

/* Set the entry flag of the saved choice row. */
void set_saved_choice_entry_flag(void) {
    set_script_flag_bit(scene_saved_choice_row->entry_flag);
}
