#include "common.h"
#include "shared/game_state.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"

/* Records an object action in the dungeon buffer, combining compatible entries. */
void append_packed_action_record(ActorRecord *actor, s32 action_code, s32 payload, s16 extra_byte) {
    ActionLog *state = &GAME_STATE->log;
    u16 saved_action = action_code;
    s32 saved_payload = payload;
    s8 saved_extra = extra_byte;
    ActionLogEntry *entry;
    ActionLogEntry *old_entry;
    s32 compare_kind;
    s32 kind;
    u8 kind_byte;
    s32 shifted_action;
    s32 entry_action;
    u8 entry_tag;
    s32 flag_bit;
    s16 action_offset;
    u32 dispatch_index;

    if (dungeon_floor_flags & FLOOR_NO_SPAWNS) {
        return;
    }
    if (state->head.flags & LOG_PLAYBACK) {
        return;
    }
    if (state->head.length >= 0xF01U) {
        return;
    }

    entry = state->data + state->head.length;
    compare_kind = FACING_DIRECTION(actor->facing);
    kind_byte = compare_kind;
    kind = kind_byte;

    if (entry->action != 0) {
        if ((entry->action & 7) != compare_kind ||
            (shifted_action = (s16)action_code,
             entry_action = entry->action,
             entry_action &= LOG_ACTION_CODE_MASK,
             entry_action != shifted_action) ||
            entry->payload >= 0x7F) {
            state->head.length++;
            entry++;
            entry->action = 0;
            entry->payload = 0;
        }
    }

    action_offset = saved_action - 8;
    dispatch_index = action_offset;
    switch (dispatch_index) {
    case 0:
    case 8:
    case 16:
    case 24:
    case 32:
    case 88:
        entry->action = saved_action | kind;
        entry->payload++;
        break;
    case 40:
    case 56:
    case 160:
        entry->action = saved_action | kind;
        entry->payload = saved_payload | 0x80;
        break;
    case 64:
        entry->action = saved_action | kind;
        entry->payload = saved_payload | 0x80;
        entry[1].payload = saved_extra;
        entry[1].action = 0;
        state->head.length += 2;
        entry++;
        break;
    case 104:
    case 112:
    case 120:
    case 136:
        old_entry = entry;
        entry_tag = saved_action | kind;
        entry = find_matching_action_record(entry_tag, (saved_payload & 1) << 5);
        flag_bit = (saved_payload & 1) << 5;
        if (old_entry != entry) {
            state->head.length--;
            entry->action = entry_tag;
            entry->payload = flag_bit | -0x80 | (saved_extra & 0x1F);
            return;
        }
                /* fall through */
    case 72:
    case 80:
    case 96:
    case 128:
    case 144:
    case 152:
        entry->action = saved_action | kind;
        entry->payload = ((saved_payload & 1) << 5) | -0x80 | (saved_extra & 0x1F);
        break;
    default:
        break;
    }

    entry[1].action = 0;
    entry[1].payload = 0;
}
