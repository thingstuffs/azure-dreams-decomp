#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"

typedef struct {
    u8 pad[0xB0];
    s16 boss_active;
    s16 script_active;
} StateData;

typedef struct {
    u32 value;
} __attribute__((packed)) Unaligned32;

extern void clear_actor_pending_update_markers(void *state);

extern Unaligned32 ghosh_boss_script_log_data;

/* Initialize shared state and update the two active entries and their header flags. */
void initialize_ghosh_boss_script(void)
{
    s32 entry_index;
    StateData *state_data;
    u8 *entry_header;

    ghosh_command_stream = ghosh_boss_default_command_stream;
    state_data = NODE_BODY(ghosh_boss_node);
    ghosh_command_ticks = 0;
    {
        Unaligned32 *source;
        Unaligned32 *destination;

        state_data->script_active = 1;
        state_data->boss_active = 1;

        destination = (Unaligned32 *)GAME_STATE->log_data;
        source = &ghosh_boss_script_log_data;
        *destination = *source;

        {
            GameState *state_page;
            u32 state_flags;

            state_page = GAME_STATE;
            dungeon_floor_flags |= 0x08000000;
            state_flags = state_page->log.head.flags;
            state_page->log.head.cursor = 0;
            state_page->log.head.repeat = 0;
            state_page->log.head.length = 0;
            state_page->log.data = (u8 *)&ghosh_boss_script_log_data;
            state_page->log.head.flags = (state_flags | 9) & 0xFFEF;
        }
    }

    for (entry_index = 0; entry_index < 2; entry_index++) {
        void *entry = *(void **)((u8 *)dungeon_actor_ring_anchor + entry_index * 4 + 0xAC);

        if (entry != 0) {
            clear_actor_pending_update_markers(entry);
            unlink_entity_node(*(void **)((u8 *)dungeon_actor_ring_anchor + entry_index * 4 + 0xAC));
            entry_header = *(u8 **)((u8 *)dungeon_actor_ring_anchor + entry_index * 4 + 0xAC);
            entry_header -= 0x20;
            *(u32 *)(entry_header + 0x10) |= 0x80000000;
        }
    }
}
