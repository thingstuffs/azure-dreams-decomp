#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town.h"

typedef struct CallbackTable {
    u8 pad_00[0x2C8];
    s32 (*callback)(s32);
} CallbackTable;

#include "town/data.h"
#include "town/scene.h"

/* Initialize callback data, invoke the owner callback, and dispatch conditional updates. */
#include "modules/town_ovl_5ff1d0.h"

void start_casino_slot_and_update_flags(void)
{
    s32 zero = 0;
    s32 (*callback)(s32);
    Rec_D_80016000 *owner;
    CallbackTable *table;

    owner = town_scene_root;
    table = ((CallbackTable *)owner->services);
    callback = table->callback;
    D_800179D8 = &casino_slot_scene_record;
    callback(zero);

    if (get_script_flag_mask(F_sbs32_pad24) != 0) {
        if (town_pair_table_has_first(0xB) != 0) {
            set_script_flag_bit(F_sbs43_pad12);
            if (get_script_flag_mask(F_sbs43_pad13) == 0) {
                set_script_flag_bit(F_sbs43_pad11);
                return;
            }
        } else {
            clear_script_flag_bit(F_sbs43_pad12);
            set_script_flag_bit(F_sbs43_pad11);
            return;
        }
    }
    clear_script_flag_bit(F_sbs43_pad11);
}
