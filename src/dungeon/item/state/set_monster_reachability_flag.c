#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "dungeon/item/state.h"
#include "dungeon/data.h"
/* Sets flag 0x400000 once when the blocking flag is clear and either threshold is met. */
s16 set_monster_reachability_flag(void) {
    DungeonActorPage *flag_page = (DungeonActorPage *)0x800E0000;
    s32 flags = flag_page->floor_flags;

    if (flags & 0x10000000) {
        return 0;
    }
    if (((PlayerRecord *)dungeon_actor_ring_anchor)->floor_turns <= 0x400 && GAME_STATE->log.head.length <= 0xC00) {
        return 0;
    }
    if (flags & 0x400000) {
        return 0;
    }
    flag_page->floor_flags = flags | 0x400000;
    return 1;
}
