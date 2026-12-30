#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"

/* Return the entry list of the indexed active room. */
DungeonRoomEntry *get_active_room_entries(s16 room_index) {
    DungeonRoomEntry *entries;

    entries = NULL;
    if (room_index >= 0) {
        DungeonRoom *rooms;
        DungeonRoom *room;

        rooms = dungeon_rooms;
        room = &rooms[room_index];
        if (room->active == ROOM_INACTIVE) {
            return NULL;
        }
        entries = room->entries;
    }
    return entries;
}
