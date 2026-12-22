#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/data.h"



/* Resets global state fields and flags and loads the configured value. */
void reset_beldo_effect_state(void) {
    GameState *page = GAME_STATE;
    u16 flags;
    ActionLogEntry *value;

    flags = page->log.head.flags;
    /* Signed halfword stores keep the script load after the three clears. */
    *(s16 *)&page->log.head.cursor = 0; /* BYTES: the member store moves the script load */
    *(s16 *)&page->log.head.repeat = 0; /* BYTES: the member store moves the script load */
    *(s16 *)&page->log.head.length = 0; /* BYTES: the member store moves the script load */
    page->log.head.flags = (flags | 9) & 0xFFEF;
    value = beldo_reset_log_script_pointer;
    page->log.data = value;
}
