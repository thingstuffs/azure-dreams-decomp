#include "common.h"
#include "shared/game_state.h"
#include "dungeon/item.h"

/* Returns the current script entry, updating its index and repeat count. */
s16 *read_monster_script_entry(void) {
    ActionLog *script;
    u16 entry_index;
    s16 *script_entry;

    script = &GAME_STATE->log;
    entry_index = script->head.cursor;
    script_entry = &((s16 *)script->data)[entry_index];

    if (script->head.repeat == 0) {
        s8 *count_byte = (s8 *)--script_entry;

        script->head.cursor = entry_index - 1;
        if (*count_byte >= 0) {
            s32 repeat_count;

            repeat_count = *(u8 *)count_byte;
            script->head.repeat = repeat_count - 1;
        } else {
            script->head.repeat = 0;
        }
    } else {
        script->head.repeat = script->head.repeat - 1;
    }
    return script_entry;
}
