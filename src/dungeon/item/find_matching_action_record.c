#include "common.h"
#include "shared/game_state.h"
#include "dungeon/item.h"
#include "dungeon/data.h"
#include "shared/action_log_codes.h"

/* Search back through the trailing familiar commands for a match; return it, or the free slot after the log at
 * another action, or else the first entry. */
ActionLogEntry *find_familiar_action_log_slot(s32 wanted_kind, s32 wanted_flag) {
    s32 entry_index;
    s32 kind_group;
    s32 group_70;
    s32 group_78;
    s32 group_80;
    s32 group_90;
    ActionLogEntry *entries;
    ActionLogEntry *entry;

    entry_index = GAME_STATE->log.head.write_index - 1;
    entries = GAME_STATE->log.entries;
    if (entry_index >= 0) {
        group_70 = LOG_ACTION_FAMILIAR_FACING;
        group_78 = LOG_ACTION_FAMILIAR_BEHAVIOR;
        group_80 = LOG_ACTION_FAMILIAR_ACTION;
        group_90 = LOG_ACTION_FAMILIAR_FORMATION;
        wanted_kind &= 0xFF;
        wanted_flag &= 0xFF;
        do {
            entry = &entries[entry_index];
            kind_group = entry->action & LOG_ACTION_CODE_MASK;
            if (kind_group == group_70 || kind_group == group_78 || kind_group == group_80 || kind_group == group_90) {
                if (entry->action == wanted_kind
                    && (entry->payload & (1 << LOG_FAMILIAR_SHIFT)) == wanted_flag) {
                    return entry;
                }
            } else {
                return entries + GAME_STATE->log.head.write_index;
            }
            entry_index--;
        } while (entry_index >= 0);
    }
    return entries;
}
