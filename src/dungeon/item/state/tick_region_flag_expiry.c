#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "shared/dungeon_floor.h"
#include "shared/item_ids.h"
#include "dungeon/level/room_flags.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/item/message.h"
#include "dungeon/item/state.h"
#include "dungeon/data.h"
/* Counts active dungeon ticks, optionally reports expiry and clears room flag 2, then removes the timer. */
void tick_region_flag_expiry(RegionFlagExpiryBody *body)
{
    s32 entry_index;
    if (dungeon_status_flags_alias & TURN_PLAYER_ACTED) {
        body->ticks_remaining--;
        if (body->ticks_remaining <= 0) {
            if (body->item_id == ITEM_HOLY_BELL) {
                display_formatted_context_message(holy_bell_expiry_message);
                entry_index = body->room_index;
                dungeon_rooms[entry_index].flags &= ~ROOM_HOLY_BEAM;
            }
            NODE_MARK_REMOVE(body);
        }
    }
}
