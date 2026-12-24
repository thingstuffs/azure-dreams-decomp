#include "common.h"
#include "shared/game_state.h"
#include "dungeon/item.h"

/* Returns the current script entry, updating its index and repeat count. */
ActionLogEntry *read_monster_script_entry(void) {
    ActionLog *log = &GAME_STATE->log;
    u16 cursor = log->head.cursor;
    ActionLogEntry *entry = &log->data[cursor];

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
