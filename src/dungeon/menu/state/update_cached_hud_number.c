#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "dungeon/menu/state.h"


typedef struct S_800DC000_1 {
    u8 pad_00[0x4];
    s32 unk_04;
} S_800DC000_1;   /* arg0 in update_cached_hud_number */

/* Handle changes to the state value and update its cached copy. */
void update_cached_hud_number(S_800DC000_1 *cache) {
    /* BYTES: Keep the address of the player slot. Caching the player pointer changes the function. */
    ActorRecord **state = &primary_actor_record;

    if (((PlayerRecord *)*state)->dungeon_money != cache->unk_04) {
        draw_hud_number_tall(((PlayerRecord *)*state)->dungeon_money, cache->unk_04, 8, 0x1A8, 0x1E0, 0);
        cache->unk_04 = ((PlayerRecord *)*state)->dungeon_money;
    }
}
