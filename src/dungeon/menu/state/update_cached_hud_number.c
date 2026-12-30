#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "dungeon/hud/display_setup.h"

/* Redraw the eight-place money field and update its cache when the player's dungeon money changes. */
void update_cached_hud_number(DungeonMenuSetupBody *cache, MenuDisplayNode *unused_node) {
    if (((PlayerRecord *)primary_actor_record)->dungeon_money != cache->cached_money) {
        draw_hud_number_tall(((PlayerRecord *)primary_actor_record)->dungeon_money, cache->cached_money, 8, 424, 480,
                             HUD_NUMBER_PAD_SEPARATE);
        cache->cached_money = ((PlayerRecord *)primary_actor_record)->dungeon_money;
    }
}
