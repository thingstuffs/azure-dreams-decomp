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
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/tile.h"

/* Starts the summoning action and picks a tile near the one ahead; with a monster carried, takes a second tile, not
 * the first. Returns 1 if found. */
s32 begin_familiar_summoning(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             DungeonItemEntry *item) {
    s16 candidate_x;
    s16 candidate_y;
    s16 checked_x;
    s16 checked_y;
    u16 reserve_or_found;
    s32 species_test;
    s32 shifted_reserve;
    s32 direction_index;
    s32 shifted_found;
    s8 next_y;
    ActorRecord *child;

    reserve_or_found = 0;
    child = player->carried_or_pushed_object;
    player->actor.action_id = PLAYER_STATE_SUMMON_FAMILIAR;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = NULL;
    /* BUG: after a lift that could not create its object, carried_or_pushed_object still holds
     * LIFT_TARGET_NOT_CREATED. The null test lets it through, and the species is read from address 0x14. */
    if (child != NULL) {
        /* The carried kind byte is -1 on a dropped-item body: read it signed. */
        species_test = (s8)child->creature.species;
        species_test = species_test > 0;
        reserve_or_found = species_test;
    }
    clear_player_linked_action_flags();
    sprite->frameTable = familiar_summon_frames;
    set_sprite_animation_frame(sprite, familiar_summon_frames[VIEW_DIRECTION(player->actor.creature.facing)], 0,
                               PLAYER_SPRITE_SLOT);
    selected_item_record_alias.subject.item = item;
    direction_index = FACING_DIRECTION(player->actor.creature.facing);
    player->actor.creature.target_tile_x = sprite->tile_x + dir_step_x[direction_index];
    next_y = sprite->tile_y + dir_step_y[direction_index];
    player->actor.creature.target_tile_y = next_y;
    if (find_valid_nearby_position(NULL, player->actor.creature.target_tile_x, next_y, &candidate_x, &candidate_y) !=
        0) {
        shifted_reserve = reserve_or_found << 16;
        if (shifted_reserve != 0) {
            set_tile_flags_or_count_occupant(candidate_x, candidate_y, TILE_BLOCKED);
            reserve_or_found = find_valid_nearby_position(NULL, player->actor.creature.target_tile_x,
                                                          player->actor.creature.target_tile_y, &checked_x, &checked_y);
            update_map_cell_flags_with_item_limit(candidate_x, candidate_y, TILE_BLOCKED);
            shifted_found = reserve_or_found << 16;
            if (shifted_found != 0) {
                player->actor.creature.target_tile_x = checked_x;
                player->actor.creature.target_tile_y = checked_y;
                return 1;
            }
            return 0;
        }
        player->actor.creature.target_tile_x = candidate_x;
        player->actor.creature.target_tile_y = candidate_y;
        return 1;
    }
    return 0;
}
