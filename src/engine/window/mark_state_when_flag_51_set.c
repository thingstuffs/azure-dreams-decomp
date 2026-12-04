#include "common.h"
#include "records/Rec_func_80036210_arg0.h"

#include "engine/window.h"

typedef struct S_800364BC_2 {
    u8 pad_00[0x84];
    s8 unk_84;
} S_800364BC_2;   /* ((S_800364BC_1 *)arg0)->unk_74 in request_message_advance_on_second_flag */

typedef struct S_800364BC_0 {
    u8 pad_00[0x51];
    u8 unk_51;
    u8 pad_52[0x16];
    void (*unk_68)(void *);
} S_800364BC_0;   /* arg0 in request_message_advance_on_second_flag */

/* If the flag at offset 0x51 is set, marks the linked state and selects select_menu_initializer_from_message_handler. */
void request_message_advance_on_second_flag(S_800364BC_0 *state) {
    if (state->unk_51 != 0) {
        ((S_800364BC_2 *)(((Rec_func_80036210_arg0 *)state)->unk_74))->unk_84 = 1;
        state->unk_68 = &select_menu_initializer_from_message_handler;
    }
}
