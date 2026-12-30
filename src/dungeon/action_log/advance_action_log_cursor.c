#include "common.h"
#include "shared/game_state.h"
#include "dungeon/item.h"

/* Moves the action log to its next entry and clears the repeat count. */
void advance_action_log_cursor(void) {
    GAME_STATE->log.head.repeat = 0;
    GAME_STATE->log.head.cursor++;
}
