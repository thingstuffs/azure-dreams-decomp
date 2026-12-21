#include "common.h"
#include "shared/game_state.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/data.h"

typedef struct S_8016EE8C_1 {
    u8 pad_00[0x296C];
    s32 unk_296C;
} S_8016EE8C_1;   /* page_800e in begin_multi_form_ring_script */

#include "dungeon/level/unlink_entity_node_api.h"

/*
 * Starts the multi-form ring script: resets the shared state and flags, unlinks the actors held in
 * the two ring slots, then creates the segment ring.
 */
void begin_multi_form_ring_script(void) {
    ActorRecord *familiar;
    s32 slot_index;
    ActorRecord *active_data;
    GameState *page_8001;
    ObjectNodeHeader *object_header;

    slot_index = 0;
    page_8001 = GAME_STATE;
    active_data = NODE_BODY(beldo_actor_nodes);
    active_data->tail.scratch.beldo_large.script_active = 1;
    page_8001->log.head.cursor = 0;
    page_8001->log.head.repeat = 0;
    page_8001->log.head.length = 0;
    g_dungeon_status.active_actor = 0;
    beldo_script_timer = 0;
    dungeon_floor_flags = (s32) (dungeon_floor_flags | 0x08000000);
    GAME_STATE->log.head.flags = (u16) ((GAME_STATE->log.head.flags | 9) & 0xFFEF);
    GAME_STATE->log.data = beldo_directional_log_scripts_entry_2_alias[0];
    encounter_script_cursor = multi_form_action_scripts[0];
    active_data->tail.scratch.beldo_large.script_index = 0;
    do {
        familiar = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
        if (familiar != 0) {
            unlink_entity_node(familiar);
            object_header = NODE_HEADER(dungeon_actor_ring_anchor->tail.player.familiars[slot_index]);
            *(u32 *)&object_header->update_callback |= 0x80000000;
        }
        slot_index += 1;
    } while (slot_index < 2);
    create_multi_form_segment_ring(&view_reference_entity);
}
