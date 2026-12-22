#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sys_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"



/* Leave the map screen: clear the three display flags and tear the screen down. */
void leave_map_screen_and_clear_flags(void) {
    ActorRecord *actor;
    u16 *h = (&system_update_flags);

    actor = NODE_BODY(ghosh_actor_node);
    /* BYTES: The halfword cast keeps the body address separate from the field displacement. (bytes-20261221-m10) */
    *(u16 *)&actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    dungeon_floor_flags &= 0xF7FFFFFF;
    h[0] &= 0xFFF6;
    reset_timed_sequence_data();
    func_8016E264();
}
