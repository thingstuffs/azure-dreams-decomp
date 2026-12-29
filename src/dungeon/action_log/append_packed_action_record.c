#include "common.h"
#include "shared/game_state.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"

/* Input bits used to encode the familiar slot in an action log payload. */
enum LogInputMask {
    LOG_INPUT_FAMILIAR_MASK = 1, /* Keep the collar index before shifting it into the log payload */
};

/* Number of action log entries consumed by an item use. */
enum LogUseItemSize {
    LOG_USE_ITEM_ENTRIES = 2, /* Advance past the item action and its target item payload */
};

/* First ActionLogHeader.write_index at which recording stops. */
enum LogRecordingLimit {
    LOG_RECORDING_LIMIT = 0xF01U, /* Stop accepting actions before the inline entry buffer fills */
};

/* Records an object action in the dungeon buffer, combining compatible entries. */
void append_packed_action_record(ActorRecord *actor, s32 action_code, s32 payload, s16 extra_byte) {
    ActionLog *log = &GAME_STATE->log;
    s16 saved_action = action_code;
    s32 saved_payload = payload;
    s8 saved_extra = extra_byte;
    ActionLogEntry *entry;
    ActionLogEntry *old_entry;
    s32 direction;
    s32 direction_bits;
    u8 direction_byte;
    s32 wanted_action;
    s32 entry_action;
    u8 entry_tag;
    s32 familiar_bit;

    if (dungeon_floor_flags & FLOOR_NO_SPAWNS) {
        return;
    }
    if (log->head.flags & LOG_PLAYBACK) {
        return;
    }
    if (log->head.write_index >= LOG_RECORDING_LIMIT) {
        return;
    }

    entry = log->data + log->head.write_index;
    direction = FACING_DIRECTION(actor->creature.facing);
    direction_byte = direction;
    direction_bits = direction_byte;

    if (entry->action != 0) {
        if ((entry->action & DIRECTION_MASK) != direction ||
            (wanted_action = (s16)action_code,
             entry_action = entry->action,
             entry_action &= LOG_ACTION_CODE_MASK,
             entry_action != wanted_action) ||
            entry->payload >= 0x7F) {
            log->head.write_index++;
            entry++;
            entry->action = 0;
            entry->payload = 0;
        }
    }

    switch (saved_action) {
    case LOG_ACTION_MOVE:
    case LOG_ACTION_WAIT:
    case LOG_ACTION_ATTACK:
    case LOG_ACTION_LIFT:
    case LOG_ACTION_PUT_DOWN:
    case LOG_ACTION_HATCH_TURN:
        entry->action = saved_action | direction_bits;
        entry->payload++;
        break;
    case LOG_ACTION_JUMP_OR_THROW:
    case LOG_ACTION_LEAVE_ITEM:
    case LOG_ACTION_HATCH_STOP:
        entry->action = saved_action | direction_bits;
        entry->payload = saved_payload | 0x80;
        break;
    case LOG_ACTION_USE_ITEM:
        entry->action = saved_action | direction_bits;
        entry->payload = saved_payload | 0x80;
        entry[1].payload = saved_extra;
        entry[1].action = 0;
        log->head.write_index += LOG_USE_ITEM_ENTRIES;
        entry++;
        break;
    case LOG_ACTION_FAMILIAR_FACING:
    case LOG_ACTION_FAMILIAR_BEHAVIOR:
    case LOG_ACTION_FAMILIAR_ACTION:
    case LOG_ACTION_FAMILIAR_FORMATION:
        old_entry = entry;
        entry_tag = saved_action | direction_bits;
        entry = find_familiar_action_log_slot(entry_tag,
                                              (saved_payload & LOG_INPUT_FAMILIAR_MASK) << LOG_FAMILIAR_SHIFT);
        familiar_bit = (saved_payload & LOG_INPUT_FAMILIAR_MASK) << LOG_FAMILIAR_SHIFT;
        if (old_entry != entry) {
            log->head.write_index--;
            entry->action = entry_tag;
            entry->payload = familiar_bit | -0x80 | (saved_extra & LOG_VALUE_MASK);
            return;
        }
                /* fall through */
    case LOG_ACTION_USE_ON_FAMILIAR:
    case LOG_ACTION_HOLD_ITEM:
    case LOG_ACTION_FAMILIAR_CALL:
    case LOG_ACTION_FAMILIAR_RETURN:
    case LOG_ACTION_FREE_OR_RETURN:
    case LOG_ACTION_FUSE_FAMILIARS:
        entry->action = saved_action | direction_bits;
        entry->payload = ((saved_payload & LOG_INPUT_FAMILIAR_MASK) << LOG_FAMILIAR_SHIFT) | -0x80 |
            (saved_extra & LOG_VALUE_MASK);
        break;
    default:
        break;
    }

    entry[1].action = 0;
    entry[1].payload = 0;
}
