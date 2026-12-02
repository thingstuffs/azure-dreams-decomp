#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"


typedef struct S_8051FC84_1 {
    u8 pad_00[0x1];
    s8 unk_01;
} S_8051FC84_1;   /* ((D_80016000->unk_08 * 8) + ((s32)D_80016000->unk_40)) in set_sbs11_pad37_and_entry_state */


extern s32 theater_map_change_input;

/* Calls func_80018A64, sets the indexed entry's state to 2, and invokes the context callback. */
void set_sbs11_pad37_and_entry_state(void) {
    set_script_flag_bit(F_sbs11_pad37);
    ((S_8051FC84_1 *)(((town_scene_root->entry_index * 8)
        + ((u8 *)town_scene_root->event_data))))->unk_01 = 2;
    ((s32 (*)(s32 *))town_scene_root->services->change_map)(&theater_map_change_input);
}
