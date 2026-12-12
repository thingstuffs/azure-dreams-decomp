#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu/object_table_initialization_g00375.h"


/* Handle changes to the state value and update its cached copy. */
void update_cached_hud_number(DungeonMenuSetupBody *cache) {
    /* BYTES: Keep the address of the player slot. Caching the player pointer changes the function. */
    ActorRecord **state = &primary_actor_record;

    if (((PlayerRecord *)*state)->dungeon_money != cache->cached_money) {
        draw_hud_number_tall(((PlayerRecord *)*state)->dungeon_money, cache->cached_money, 8, 0x1A8, 0x1E0, 0);
        cache->cached_money = ((PlayerRecord *)*state)->dungeon_money;
    }
}
