#ifndef DUNGEON_LEVEL_ROOM_FLAGS_H
#define DUNGEON_LEVEL_ROOM_FLAGS_H

/* A holy room bars non-allies approaching from outside the rooms and skips ordinary attack selection. Familiar
 * orders run first. The Holy Bell timer clears the flag on expiry. */
enum DungeonRoomFlags {
    ROOM_LINKED = 0x1, /* the generator joined the room to another; the room the player is in gets it too */
    ROOM_HOLY_BEAM = 0x2,
};

#endif
