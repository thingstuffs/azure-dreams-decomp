#include "common.h"
#include "shared/object_flags.h"
#include "engine/text.h"
#include "town/minigame.h"

#include "town/minigame/keima.h"

/* Format an inactive entry's value in units of 30 and propagate its status flag. */
void format_inactive_entry_value(KeimaExitState *exit_state)
{
    s16 raw_value;
    s16 whole_units;
    s16 unit_remainder;
    char *text;
    KeimaState *status;

    status = exit_state->owner;
    raw_value = *exit_state->value;
    if (exit_state->phase != 0) {
        return;
    }

    if (raw_value >= 30000) {
        __builtin_memcpy(exit_state->text + 1, race_track_time_overflow_text, sizeof race_track_time_overflow_text);
    } else {
        whole_units = raw_value / 30;
        format_decimal_field_space_padded(whole_units, 4, exit_state->text);
        unit_remainder = raw_value % 30;
        format_decimal_field_space_padded((unit_remainder * 100) / 30, 2, exit_state->text + 5);
    }

    text = exit_state->text;
    if (text[5] == 0x20) {
        text[5] = 0x30;
    }
    if (status->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(exit_state);
    }
}
