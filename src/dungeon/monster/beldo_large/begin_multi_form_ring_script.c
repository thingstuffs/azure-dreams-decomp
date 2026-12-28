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

#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/floor_flags.h"

/* Starts Beldo's ring script: begins scripted playback in which the player survives, takes familiars out of the
 * actor ring and creates the segment ring. The script of the opening talk on floor 40
 * (beldo_first_update_pool_script) calls it; clearing active_actor ends ACTIVE_ACTOR_HELD_FOR_SCENE. */
void begin_multi_form_ring_script(void) {
    ActorRecord *familiar;
    s32 slot_index;
    ActorRecord *active_data;
    GameState *page_8001;
    ObjectNodeHeader *object_header;

    slot_index = 0;
    page_8001 = GAME_STATE;
    active_data = NODE_BODY(beldo_actor_node);
    active_data->tail.scratch.beldo_large.script_active = 1;
    page_8001->log.head.cursor = 0;
    page_8001->log.head.repeat = 0;
    page_8001->log.head.write_index = 0;
    g_dungeon_status.active_actor = 0;
    beldo_script_timer = 0;
    dungeon_floor_flags |= FLOOR_PLAYER_SURVIVES;
    GAME_STATE->log.head.flags = (GAME_STATE->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    GAME_STATE->log.data = beldo_directional_log_scripts_entry_2_alias[0];
    encounter_script_cursor = multi_form_action_scripts[0];
    active_data->tail.scratch.beldo_large.script_index = 0;
    do {
        familiar = dungeon_player_actor->tail.player.familiars[slot_index];
        if (familiar != 0) {
            unlink_entity_node(familiar);
            object_header = NODE_HEADER(dungeon_player_actor->tail.player.familiars[slot_index]);
            *(u32 *)&object_header->update_callback |= NODE_CALLBACK_RUNS;
        }
        slot_index += 1;
    } while (slot_index < 2);
    create_multi_form_segment_ring(&view_reference_entity);
}
