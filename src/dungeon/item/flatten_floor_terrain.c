#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/item.h"
#include "dungeon/actor/status.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"

#include "dungeon/player/state.h"
#include "dungeon/actor.h"
#include "engine/scene.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/effect_callbacks_api.h"
#include "dungeon/level.h"

#include "dungeon/level/floor_object_positions.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/floor_flags.h"
#include "shared/item_ids.h"
#include "dungeon/level/generation_cell.h"
#include "shared/audio_commands.h"
#include "dungeon/player.h"

struct DroppedObjectMotionBody;
/* Apply an item to a target, or when the floor flag is set flatten the floor: zero entity heights and reset tiles. */
s32 flatten_floor_terrain(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                          struct DroppedObjectMotionBody *thrown) {
    GameWork *work = &g_game_work;
    MapGrid *grid_info;
    DungeonGenerationCell *cells;
    ActorRecord *entity;
    ActorRecord *first_entity;
    DungeonFloorObjectPosition *positions;
    DungeonItemEntry *objects;
    s32 x;
    s32 y;
    s32 cell_index;
    s32 cleared_tile;
    s32 clear_mask;
    s32 slot_index;
    s32 action_type_copy;

    grid_info = &g_game_work.map;
    cells = work->map.cells;
    action_type_copy = action_type;
    if (action_type_copy == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }
    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else if (dungeon_floor_flags & FLOOR_CAN_FLATTEN) {
        create_fullscreen_fade(FULLSCREEN_FADE_WHITE, 8);
        play_sound_if_enabled(AUDIO_ITEM_AND_MAP_EFFECT);
        entity = &dungeon_player_actor->actor;
        first_entity = entity;
        do {
            entity->creature.ground_height = 0;
            entity->creature.state_flags |= ACTOR_REFRESH_GROUND;
            entity = NODE_BODY(entity->creature.next_actor_header);
        } while (entity != first_entity);
        for (slot_index = 0; slot_index < GROUND_ITEM_COUNT; slot_index++) {
            if (dungeon_ground_items[slot_index].kind != ITEM_KIND_NONE) {
                dungeon_ground_item_positions[slot_index].ground_height = 0;
            }
        }
        positions = dungeon_floor_object_positions;
        objects = floor_objects;
        for (slot_index = 0; slot_index < FLOOR_OBJECT_COUNT; slot_index++) {
            if (objects[slot_index].kind != ITEM_KIND_NONE) {
                positions[slot_index].ground_height = 0;
            }
        }
        y = 1;
        cleared_tile = CELL_KIND_CORRIDOR;
        while (y < DUNGEON_INTERIOR_END) {
            x = 1;
            do {
                if (cells[x + (y << grid_info->shiftX)].kind >= CELL_KIND_ROOM_TOP_RIGHT) {
                    cells[x + (y << grid_info->shiftX)].kind = cleared_tile;
                    cells[x + (y << grid_info->shiftX)].flags &= ~(TILE_BLOCKED | TILE_HOVER_ONLY | TILE_CHECK_HEIGHT |
                                                                   TILE_FADE_MASK | TILE_SHOWS_NEIGHBOR_SIDES);
                }
                cell_index = x + (y << grid_info->shiftX);
                x += 1;
                cells[cell_index].height = 0;
            } while (x < DUNGEON_INTERIOR_END);
            y += 1;
        }
        refresh_packed_grid_nibbles();
        clear_mask = ~(FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_LOWERED | FLOOR_GROUND_RAISED);
        dungeon_floor_flags &= clear_mask;
        flag_nodes_with_callback_for_removal(update_uneven_ground_trap);
    } else {
        display_formatted_context_message(&floor_flatten_fallback_message);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
