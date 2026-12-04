#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/state_data.h"
#include "shared/town_root.h"

/* Decrements the current entry's counter for 0x5C8, otherwise checks 0x11FC. */
s32 tick_scene_counter(void) {
    s32 result;

    if (get_script_flag_mask(F_sbs11_pad37) != 0) {
        {
            Rec_D_80016000 *context;
            TownTheaterEntry *entry;
            context = town_scene_root;
            entry = (TownTheaterEntry *)((context->entry_index << 3) + (unsigned long)context->event_data);
            entry->countdown -= 1;
        }
        result = 0;
        {
            Rec_D_80016000 *context;
            TownTheaterEntry *entry;
            context = town_scene_root;
            entry = (TownTheaterEntry *)((context->entry_index << 3) + (unsigned long)context->event_data);
            if (entry->countdown == 0) {
                clear_script_flag_bit(F_sbs11_pad37);
            }
        }
        return result;
    }
    result = get_script_flag_mask(Fp_pool_open) != 0;
    return result;
}
