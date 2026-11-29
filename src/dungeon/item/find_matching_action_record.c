#include "common.h"
#include "shared/game_state.h"
#include "dungeon/item.h"
#include "dungeon/data.h"

typedef struct {
    u8 payload;
    u8 action;
} ActionLogEntry;

/* Scan backward through special entry kinds for a matching kind and flag bit. */
void *find_matching_action_record(s32 wanted_kind, s32 wanted_flag) {
    s32 entry_index;
    s32 kind_group;
    s32 group_70;
    s32 group_78;
    s32 group_80;
    s32 group_90;
    ActionLogEntry *entries;
    ActionLogEntry *entry;

    entry_index = GAME_STATE->log.head.length - 1;
    entries = (ActionLogEntry *)GAME_STATE->log_data;
    if (entry_index >= 0) {
        group_70 = 0x70;
        group_78 = 0x78;
        group_80 = 0x80;
        group_90 = 0x90;
        wanted_kind &= 0xFF;
        wanted_flag &= 0xFF;
        do {
            entry = &entries[entry_index];
            kind_group = entry->action & 0xF8;
            if (kind_group == group_70 || kind_group == group_78 || kind_group == group_80 || kind_group == group_90) {
                if (entry->action == wanted_kind
                    && (entry->payload & 0x20) == wanted_flag) {
                    return entry;
                }
            } else {
                return entries + GAME_STATE->log.head.length;
            }
            entry_index--;
        } while (entry_index >= 0);
    }
    return entries;
}
