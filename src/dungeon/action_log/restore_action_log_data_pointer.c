#include "common.h"
#include "shared/game_state.h"
#include "dungeon/item.h"

/* Puts the action log's data pointer back to its first entry. */
void restore_action_log_data_pointer(void) {
    GAME_STATE->log.active_entries = GAME_STATE->log.entries;
}
