#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"


/* Return the entry list of the indexed active room. */
DungeonRoomEntry *get_active_room_entries(s16 entry_index) {
    DungeonRoomEntry *entries;

    entries = 0;
    if (entry_index >= 0) {
        DungeonRoom *rooms;
        DungeonRoom *room;
        s32 is_active;

        rooms = dungeon_rooms;
        room = &rooms[entry_index];
        is_active = room->active;
        if (is_active == 0) {
            return 0;
        }
        entries = room->entries;
    }
    return entries;
}
