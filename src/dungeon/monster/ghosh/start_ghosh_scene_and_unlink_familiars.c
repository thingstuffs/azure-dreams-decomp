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

/* Start playback with the log selected by actor_direction_dispatch_key. Face Ghosh toward the player,
 * select the action script for that facing and unlink the familiars from the actor ring. */
void start_ghosh_scene_and_unlink_familiars(void) {
    ActorRecord *script_actor;
    u16 facing_flags;
    s16 familiar_index;
    u16 facing;
    u16 lookup_key;
    SpriteFrameState *ghosh_sprite;
    ObjectNodeHeader *active_object;
    ActorRecord *ghosh_body;
    ObjectNodeHeader *familiar_node;
    GameState *game;

    game = GAME_STATE;
    script_actor = NODE_BODY(ghosh_actor_node);
    script_actor->tail.scratch.ghosh.script_active = GHOSH_SCRIPT_ACTIVE;
    game->log.head.cursor = 0;
    game->log.head.repeat = 0;
    game->log.head.write_index = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
    active_object = ghosh_actor_node;
    game->log.head.flags = (game->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    lookup_key = actor_direction_dispatch_key;
    game->log.active_entries = ghosh_direction_log_scripts[FACING_DIRECTION(lookup_key)];
    ghosh_sprite = active_object->sprite;
    spell_effect_selector_cache = SPELL_CACHE_INVALID;
    ghosh_body = NODE_BODY(active_object);
    facing =
        get_rounded_facing_and_rounding_flag(ghosh_sprite->tile_x, ghosh_sprite->tile_y, reference_tile_object.tile_x,
                                             reference_tile_object.tile_y, &facing_flags);
    ghosh_body->creature.facing = facing;
    ghosh_script_repeat_count = 0;
    ghosh_script_cursor = ghosh_direction_action_scripts[(facing >> DIRECTION_SHIFT) & DIRECTION_MASK];

    for (familiar_index = 0; familiar_index < 2; familiar_index++) {
        ActorRecord *actor = dungeon_player_actor->actor.tail.player.familiars[familiar_index];

        if (actor != NULL) {
            clear_actor_action_markers(actor);
            unlink_entity_node(dungeon_player_actor->actor.tail.player.familiars[familiar_index]);
            familiar_node = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[familiar_index]);
            *(u32 *)&familiar_node->update_callback |= NODE_CALLBACK_RUNS;
        }
    }
}
