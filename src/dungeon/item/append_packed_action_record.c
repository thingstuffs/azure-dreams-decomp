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
    s16 saved_action = action_code;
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

    if (dungeon_floor_flags & FLOOR_NO_SPAWNS) {
        return;
    }
    if (state->head.flags & LOG_PLAYBACK) {
        return;
    }
    if (state->head.write_index >= 0xF01U) {
        return;
    }

    entry = state->data + state->head.write_index;
    compare_kind = FACING_DIRECTION(actor->creature.facing);
    kind_byte = compare_kind;
    kind = kind_byte;

    if (entry->action != 0) {
        if ((entry->action & 7) != compare_kind ||
            (shifted_action = (s16)action_code,
             entry_action = entry->action,
             entry_action &= LOG_ACTION_CODE_MASK,
             entry_action != shifted_action) ||
            entry->payload >= 0x7F) {
            state->head.write_index++;
            entry++;
            entry->action = 0;
            entry->payload = 0;
        }
    }

    switch (saved_action) {
    case 8:
    case 16:
    case 24:
    case 32:
    case 40:
    case 96:
        entry->action = saved_action | kind;
        entry->payload++;
        break;
    case 48:
    case 64:
    case 168:
        entry->action = saved_action | kind;
        entry->payload = saved_payload | 0x80;
        break;
    case 72:
        entry->action = saved_action | kind;
        entry->payload = saved_payload | 0x80;
        entry[1].payload = saved_extra;
        entry[1].action = 0;
        state->head.write_index += 2;
        entry++;
        break;
    case 112:
    case 120:
    case 128:
    case 144:
        old_entry = entry;
        entry_tag = saved_action | kind;
        entry = find_familiar_action_log_slot(entry_tag, (saved_payload & 1) << LOG_FAMILIAR_SHIFT);
        flag_bit = (saved_payload & 1) << LOG_FAMILIAR_SHIFT;
        if (old_entry != entry) {
            state->head.write_index--;
            entry->action = entry_tag;
            entry->payload = flag_bit | -0x80 | (saved_extra & LOG_VALUE_MASK);
            return;
        }
                /* fall through */
    case 80:
    case 88:
    case 104:
    case 136:
    case 152:
    case 160:
        entry->action = saved_action | kind;
        entry->payload = ((saved_payload & 1) << LOG_FAMILIAR_SHIFT) | -0x80 | (saved_extra & LOG_VALUE_MASK);
        break;
    default:
        break;
    }

    entry[1].action = 0;
    entry[1].payload = 0;
}
