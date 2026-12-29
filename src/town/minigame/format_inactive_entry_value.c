#include "common.h"
#include "shared/object_flags.h"
#include "engine/text.h"
#include "town/minigame.h"

#include "town/minigame/keima.h"

/* In phase 0, shows a race time counted in thirtieths as whole units and hundredths, or an overflow text, and
 * retires with its owner. */
void format_race_track_time_text(KeimaExitState *exit_state)
{
    s16 ticks;
    s16 whole_units;
    s16 unit_remainder;
    char *text;
    KeimaState *course;

    course = exit_state->owner;
    ticks = *exit_state->time;
    if (exit_state->phase != 0) {
        return;
    }

    if (ticks >= KEIMA_LAP_TIME_CAP) {
        __builtin_memcpy(exit_state->text + 1, race_track_time_overflow_text, sizeof race_track_time_overflow_text);
    } else {
        whole_units = ticks / 30;
        format_decimal_field_space_padded(whole_units, 4, exit_state->text);
        unit_remainder = ticks % 30;
        format_decimal_field_space_padded((unit_remainder * 100) / 30, 2, exit_state->text + 5);
    }

    text = exit_state->text;
    if (text[5] == 0x20) {
        text[5] = 0x30;
    }
    if (course->flags & KEIMA_CLOSE_DISPLAYS) {
        NODE_MARK_REMOVE(exit_state);
    }
}
