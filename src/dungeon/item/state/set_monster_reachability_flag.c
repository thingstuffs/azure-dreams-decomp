#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "dungeon/item/state.h"
#include "dungeon/data.h"
/* Sets flag 0x400000 once when the blocking flag is clear and either threshold is met. */
s32 set_monster_reachability_flag(void) {
    DungeonActorPage *flag_page = (DungeonActorPage *)0x800E0000;
    s32 flags = flag_page->floor_flags;
    s32 changed;

    if (flags & 0x10000000) {
        changed = 0;
        return changed;
    }

    if (*(u16 *)(((u8 *)dungeon_actor_ring_anchor) + 0x118) < 0x401) {
        if (GAME_STATE->log.head.length < 0xC01) {
            changed = 0;
            return changed;
        }
    }

    if (!(flags & 0x400000)) {
        flag_page->floor_flags = flags | 0x400000;
        changed = 1;
    } else {
        changed = 0;
    }
    return changed;
}
