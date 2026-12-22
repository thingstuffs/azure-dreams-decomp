#include "common.h"
#include "shared/object_node.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "shared/game_state.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/data.h"

/* Resets state and processes occupied entries in the two-slot object table. */
void reset_and_release_beldo_effect_slots(void) {
    s16 slot_index;
    s16 next_slot;
    void *familiar;
    u8 *saved_state;
    BeldoEffectScriptState *active_state;
    ObjectNodeHeader *object_header;
    u8 *table_page;
    u32 high_bit;
    GameState *page;
    u16 state_flags;

    slot_index = 0;
    table_page = (u8 *)0x800E0000;
    high_bit = 0x80000000;
    page = GAME_STATE;
    active_state = NODE_BODY(beldo_active_entity);
    active_state->script_active = 1;
    state_flags = page->log.head.flags;
    beldo_command_ticks = 0;
    /* Signed halfword stores keep the script load after the three clears. */
    *(s16 *)&page->log.head.cursor = 0; /* BYTES: the member store moves the script load (bytes-20261221-m4) */
    *(s16 *)&page->log.head.repeat = 0; /* BYTES: the member store moves the script load (bytes-20261221-m5) */
    *(s16 *)&page->log.head.length = 0; /* BYTES: the member store moves the script load (bytes-20261221-m6) */
    state_flags = (state_flags | 9) & 0xFFEF;
    page->log.head.flags = state_flags;
    saved_state = beldo_reset_log_script_pointer;
    page->log.data = saved_state;
    beldo_effect_stream = beldo_effect_scripts[0];
    active_state->script_index = 0;

    do {
        familiar = *(void **)(*(u8 **)(table_page + 0x3D7C) + slot_index * 4 + 0xAC);
        if (familiar != 0) {
            unlink_entity_node(familiar);
            object_header = NODE_HEADER(*(void **)(*(u8 **)(table_page + 0x3D7C) + slot_index * 4 + 0xAC));
            *(u32 *)&object_header->update_callback |= high_bit;
        }
        next_slot = slot_index + 1;
        slot_index = next_slot;
    } while (next_slot < 2);
}
