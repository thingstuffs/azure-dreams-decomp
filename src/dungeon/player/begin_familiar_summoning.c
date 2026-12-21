#include "common.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/player/familiar_frames.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

/* Starts the summoning animation and finds a nearby tile, reserving space for an existing linked familiar. */
s32 begin_familiar_summoning(ActorRecord *record, ObjectPosition *unused_position, SpriteFrameState *sprite, DungeonItemEntry *item) {
    s16 candidate_x;
    s16 candidate_y;
    s16 checked_x;
    s16 checked_y;
    SpriteFrameState *pointer_data = sprite;
    u16 status;
    s32 value;
    s32 direction_index;
    s32 condition;
    s8 next_y;
    ActorRecord *child;

    status = 0;
    child = ((PlayerRecord *)record)->unk_124;
    record->action_id = 0x31;
    record->action_phase = 0;
    record->unk_8C.handler = 0;
    if (child != 0) {
        /* The carried kind byte is -1 on a dropped-item body: read it signed. */
        value = (s8)child->species;
        value = value > 0;
        status = value;
    }
    clear_player_linked_action_flags();
    pointer_data->frameTable = familiar_summon_frames;
    set_sprite_animation_frame(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + record->facing + 0x100) >> 9) & 7)
        + familiar_summon_frames), 0, 1);
    selected_item_record_alias.item = item;
    direction_index = (record->facing >> 8) & 0xE;
    record->target_tile_x = pointer_data->tile_x + (s8)dir_step_x[direction_index >> 1];
    next_y = pointer_data->tile_y + (s8)dir_step_y[direction_index >> 1];
    record->target_tile_y = next_y;
    if ((find_valid_nearby_position(0, record->target_tile_x, next_y, &candidate_x, &candidate_y) << 0x10) != 0) {
        value = status << 0x10;
        if (value != 0) {
            cycle_map_cell_flags(candidate_x, candidate_y, 0x8000);
            status = find_valid_nearby_position(0, record->target_tile_x, record->target_tile_y, &checked_x, &checked_y);
            update_map_cell_flags_with_item_limit(candidate_x, candidate_y, 0x8000);
            condition = status << 0x10;
            if (condition != 0) {
                record->target_tile_x = (s8) (u8) checked_x;
                record->target_tile_y = (s8) (u8) checked_y;
                return 1;
            }
            return 0;
        }
        record->target_tile_x = (s8) (u8) candidate_x;
        record->target_tile_y = (s8) (u8) candidate_y;
        return 1;
    }
    return 0;
}
