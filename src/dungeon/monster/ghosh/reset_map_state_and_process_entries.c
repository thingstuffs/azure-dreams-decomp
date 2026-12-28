#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/data.h"
#include "dungeon/actor/spell_effect_cache_data.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"


/* Start Ghosh's scripted playback with the scripts for its direction, turn it to the player and take familiars out of
 * the actor ring. */
void start_ghosh_scene_and_unlink_familiars(void) {
    void *body;
    ActorRecord *actor_2;
    u16 coord_aux;
    s16 entry_slot;
    u16 coord_result;
    u16 lookup_key;
    SpriteFrameState *map_object;
    ObjectNodeHeader *active_object;
    ActorRecord *map_data;
    ObjectNodeHeader *entry;
    GameState *sys_work;

    entry_slot = 0;
    sys_work = GAME_STATE;
    body = ghosh_actor_node + 1;
    actor_2 = body;
    actor_2->tail.scratch.ghosh.script_active = 1;
    sys_work->log.head.cursor = 0;
    sys_work->log.head.repeat = 0;
    sys_work->log.head.write_index = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
    active_object = ghosh_actor_node;
    sys_work->log.head.flags = (sys_work->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    lookup_key = actor_direction_dispatch_key;
    sys_work->log.data = ghosh_direction_log_scripts[FACING_DIRECTION(lookup_key)];
    map_object = active_object->sprite;
    spell_effect_selector_cache = -1;
    map_data = NODE_BODY(active_object);
    coord_result = get_rounded_facing_and_rounding_flag(map_object->tile_x, map_object->tile_y,
                           reference_tile_object.tile_x, reference_tile_object.tile_y, &coord_aux);
    map_data->creature.facing = coord_result;
    ghosh_script_repeat_count = 0;
    ghosh_script_cursor = ghosh_direction_action_scripts[(coord_result >> DIRECTION_SHIFT) & DIRECTION_MASK];

    for (entry_slot = 0; entry_slot < 2; entry_slot++) {
        ActorRecord *actor = dungeon_player_actor->tail.player.familiars[entry_slot];

        if (actor != 0) {
            clear_actor_action_markers(actor);
            unlink_entity_node(dungeon_player_actor->tail.player.familiars[entry_slot]);
            entry = NODE_HEADER(dungeon_player_actor->tail.player.familiars[entry_slot]);
            *(u32 *)&entry->update_callback |= NODE_CALLBACK_RUNS;
        }
    }

}
