#include "common.h"
#include "engine/window.h"
#include "engine/window/attached_message_window.h"

#include "engine/window/message.h"
#include "slus/data.h"

typedef struct S_80035ABC_0 {
    u8 pad_00[0x2];
    u16 unk_02;
} S_80035ABC_0;   /* arg1 in shrink_window_extent_to_minimum */

/* Decreases the entry value by 16, clamping it to 2 and switching handlers below 2. */
void shrink_window_extent_to_minimum(AttachedMessageWindowBody *window, S_80035ABC_0 *entry) {
    u16 reduced_value;

    reduced_value = entry->unk_02 - 0x10;
    entry->unk_02 = reduced_value;
    if ((s16) reduced_value < 2) {
        entry->unk_02 = 2U;
        window->handler = &display_speaker_name_plate;
    }
}
