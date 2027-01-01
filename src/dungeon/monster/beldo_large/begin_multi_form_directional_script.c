#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/data.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
#include "dungeon/monster/ghosh.h"

/* Start Beldo's scripted playback with the scripts for its direction: turn it to the player, block the menu and take
 * familiars out of the actor ring. */
void begin_multi_form_directional_script(void) {
    GameState *game = GAME_STATE;
    ActorRecord *script_actor = NODE_BODY(beldo_actor_node);
    ObjectNodeHeader *node;
    ActorRecord *actor;
    SpriteFrameState *sprite;
    u16 rounding_flag;
    u16 heading;
    s32 slot;

    script_actor->tail.scratch.beldo_large.script_active = 1;
    game->log.head.cursor = 0;
    game->log.head.repeat = 0;
    game->log.head.write_index = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    node = beldo_actor_node;
    game->log.head.flags = (game->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    game->log.active_entries = beldo_directional_log_scripts[FACING_DIRECTION(actor_direction_dispatch_key)];
    sprite = node->sprite;
    dungeon_floor_flags |= FLOOR_MENU_BLOCKED;
    actor = NODE_BODY(node);
    heading = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                   reference_tile_object.tile_y, &rounding_flag);
    actor->creature.facing = heading;
    beldo_script_timer = 0;
    encounter_script_cursor = beldo_directional_action_scripts[FACING_DIRECTION(heading)];

    for (slot = 0; slot < 2; slot++) {
        ActorRecord *familiar = dungeon_player_actor->actor.tail.player.familiars[slot];

        if (familiar != NULL) {
            ObjectNodeHeader *familiar_node;

            clear_actor_action_markers(familiar);
            unlink_entity_node(dungeon_player_actor->actor.tail.player.familiars[slot]);
            familiar_node = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[slot]);
            *(u32 *)&familiar_node->update_callback |= NODE_CALLBACK_RUNS;
        }
    }
    upload_encounter_palette();
}
