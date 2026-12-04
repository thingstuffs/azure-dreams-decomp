#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"


typedef struct S_800169F8_1 {
    u8 pad_00[0x2];
    u8 unk_02;
} S_800169F8_1;



/* Decrement the current entry counter when condition 0x514 is active. */
void decrement_entry_counter_if_flag(void) {
    u8 counter;
    S_800169F8_1 *entry;

    if (get_script_flag_mask(F_sbs07_pad29) != 0) {
        entry = (town_scene_root->entry_index * 8) + ((s32)town_scene_root->event_data);
        counter = entry->unk_02;
        if (counter != 0) {
            entry->unk_02 = (u8) (counter - 1);
        }
    }
}
