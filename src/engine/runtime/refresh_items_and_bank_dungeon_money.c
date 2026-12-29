#include "common.h"

#include "engine/entity.h"
#include "engine/item.h"
#include "engine/runtime.h"
#include "engine/scene.h"

/* On return from the dungeon, updates the familiar items and adds the dungeon money to the town money, capped at one
 * billion. */
void refresh_items_and_bank_dungeon_money(void) {
    GameState *game;
    u32 total;

    reset_story_mode_and_item_flags();
    delete_negative_town_slot_familiar_items();
    store_familiar_items_to_town_monsters();

    game = GAME_STATE;
    total = game->town_money;
    total += game->carry.dungeon_money;
    game->town_money = total;
    if (total > 1000000000U) {
        game->town_money = 1000000000U;
    }
}
