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


struct DroppedObjectMotionBody;
/* Apply an item to a target, or when the floor flag is set flatten the floor: zero entity heights and reset tiles. */
s32 flatten_floor_terrain(ActorRecord *target, DungeonItemEntry *effect_arg, s16 effect_id,
    struct DroppedObjectMotionBody *thrown) {
    GameWork *work = &g_game_work;
    MapGrid *grid_info;
    TerrainMapCell *cells;
    ActorRecord *entity;
    ActorRecord *first_entity;
    DungeonFloorObjectPosition *entry_data;
    DungeonItemEntry *entry_flags;
    s32 x;
    s32 y;
    s32 cell_index;
    s32 cleared_tile;
    s32 clear_mask;
    s32 effect_counter;
    s32 effect_code;

    grid_info = &g_game_work.map;
    cells = work->map.cells;
    effect_code = effect_id;
    if (effect_code == 13) {
        return resolve_item_attack(effect_arg, thrown);
    }
    if (target == dungeon_player_actor) {
        ((PlayerRecord *)target)->pending_item_action = effect_arg;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if ((u32)target < KSEG1_BASE) {
        display_actor_item_status_message(target, effect_arg);
        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, effect_arg) == 0) {
            place_actor_item(target, effect_arg);
            return 1;
        }
    } else if (dungeon_floor_flags & FLOOR_CAN_FLATTEN) {
        create_fullscreen_fade(1, 8);
        play_sound_if_enabled(0x80F);
        entity = dungeon_player_actor;
        first_entity = entity;
        do {
            entity->creature.ground_height = 0;
            entity->creature.state_flags |= ACTOR_REFRESH_GROUND;
            entity = NODE_BODY(entity->creature.next_actor_header);
        } while (entity != first_entity);
        for (effect_counter = 0; effect_counter < GROUND_ITEM_COUNT; effect_counter++) {
            if (dungeon_ground_items[effect_counter].kind != 0) {
                dungeon_ground_item_positions[effect_counter].ground_height = 0;
            }
        }
        entry_data = dungeon_floor_object_positions;
        entry_flags = floor_objects;
        for (effect_counter = 0; effect_counter < FLOOR_OBJECT_COUNT; effect_counter++) {
            if (entry_flags[effect_counter].kind != 0) {
                entry_data[effect_counter].ground_height = 0;
            }
        }
        y = 1;
        cleared_tile = 0x68;
        while (y < 0x3F) {
            x = 1;
            do {
                if (cells[x + (y << grid_info->shiftX)].face_index >= 0xBU) {
                    cells[x + (y << grid_info->shiftX)].face_index = cleared_tile;
                    cells[x + (y << grid_info->shiftX)].flags &= ~(TILE_BLOCKED | TILE_HOVER_ONLY | TILE_CHECK_HEIGHT | TILE_FADE_MASK | TILE_SHOWS_NEIGHBOR_SIDES);
                }
                cell_index = x + (y << grid_info->shiftX);
                x += 1;
                cells[cell_index].height_offset = 0;
            } while (x < 0x3F);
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
    clear_item_slot(effect_arg);
    return 1;
}
