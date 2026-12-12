#include "common.h"
#include "shared/object_flags.h"
#include "engine/text.h"

#include "town/minigame/keima.h"

/* Format an inactive entry's value in units of 30 and propagate its status flag. */
void format_inactive_entry_value(KeimaExitState *entry)
{
    s16 raw_value;
    s16 whole_units;
    s16 unit_remainder;
    char *text;
    KeimaState *status;

    status = entry->owner;
    raw_value = *entry->value;
    if (entry->phase != 0) {
        return;
    }

    if (raw_value >= 30000) {
        char *overflow_text;

        overflow_text = entry->text;
        *(RaceTrackOverflowText *)(overflow_text + 1) = race_track_time_overflow_text;
    } else {
        whole_units = raw_value / 30;
        format_decimal_field_space_padded(whole_units, 4, entry->text);
        unit_remainder = raw_value % 30;
        format_decimal_field_space_padded((unit_remainder * 100) / 30, 2, entry->text + 5);
    }

    text = entry->text;
    if (text[5] == 0x20) {
        text[5] = 0x30;
    }
    if (status->flags & NODE_REMOVE) {
        NODE_HEADER(entry)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
