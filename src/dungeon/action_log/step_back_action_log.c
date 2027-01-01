#include "common.h"
#include "shared/game_state.h"
#include "dungeon/item.h"

/* Back up one action log repeat, stepping to the previous entry and restoring its repeat count when necessary.
 * Return the entry reached. */
ActionLogEntry *step_back_action_log(void) {
    ActionLog *log = &GAME_STATE->log;
    u16 cursor = log->head.cursor;
    ActionLogEntry *entry = &log->active_entries[cursor];

    if (log->head.repeat == 0) {
        entry--;
        log->head.cursor = cursor - 1;
        if ((s8)entry->payload >= 0) {
            log->head.repeat = entry->payload - 1;
        } else {
            log->head.repeat = 0;
        }
    } else {
        log->head.repeat--;
    }
    return entry;
}
