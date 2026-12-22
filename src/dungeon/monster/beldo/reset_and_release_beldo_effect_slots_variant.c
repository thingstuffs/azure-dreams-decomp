/* A second version of reset_and_release_beldo_effect_slots for the stale Beldo bank. It reads offset 0x397C of the fixed page 0x800E0000 where the other reads 0x3D7C, and uses that bank's data. */
#include "common.h"
#include "dungeon/stale_bank_imports.h"
#include "shared/game_state.h"
#include "dungeon/data.h"

typedef struct ActiveState {
    u8 pad_00[0xB8];
    s16 script_index;
    s8 script_active;
} ActiveState;

/* Resets state and processes occupied entries in the two-slot object table. */
#include "dungeon.h"

void reset_and_release_beldo_effect_slots_variant(void) {
    s16 slot_index;
    s16 next_slot;
    s32 object_addr;
    s32 slot_offset;
    ActionLogEntry *saved_state;
    s32 saved_value;
    ActiveState *active_state;
    void *object_header;
    u8 *table_page;
    u32 high_bit;
    GameState *flags_base;
    u16 state_flags;

    slot_index = 0;
    table_page = (u8 *)0x800E0000;
    high_bit = 0x80000000;
    flags_base = GAME_STATE;
    active_state = (ActiveState *)(beldo_active_entity_stale_bank + 0x20);
    active_state->script_active = 1;
    state_flags = flags_base->log.head.flags;
    beldo_command_ticks_stale_bank = 0;
    /* BYTES: Signed halfword stores keep the script load after the three clears. */
    *(s16 *)&flags_base->log.head.cursor = 0;
    *(s16 *)&flags_base->log.head.repeat = 0; /* BYTES: the member store moves the script load */
    *(s16 *)&flags_base->log.head.length = 0; /* BYTES: the member store moves the script load */
    state_flags = (state_flags | 9) & 0xFFEF;
    flags_base->log.head.flags = state_flags;
    saved_state = beldo_reset_log_data_pointer;
    flags_base->log.data = saved_state;
    saved_value = beldo_effect_scripts_stale_bank;
    active_state->script_index = 0;
    beldo_effect_stream_stale_bank = saved_value;

    do {
        slot_offset = (slot_index << 16) >> 14;
        object_addr = *(s32 *)(slot_offset + *(s32 *)(table_page + 0x397C) + 0xAC);
        if (object_addr != 0) {
            func_80098E28(object_addr);
            object_header = (void *)(*(s32 *)(slot_offset + *(s32 *)(table_page + 0x397C) + 0xAC) - 0x20);
            *(u32 *)((u8 *)object_header + 0x10) |= high_bit;
        }
        next_slot = slot_index + 1;
        slot_index = next_slot;
    } while (next_slot < 2);
}
