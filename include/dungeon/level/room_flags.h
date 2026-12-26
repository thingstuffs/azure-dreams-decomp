#ifndef DUNGEON_LEVEL_ROOM_FLAGS_H
#define DUNGEON_LEVEL_ROOM_FLAGS_H

/* use_item_to_make_room_holy announces Holy Beam and sets bit 2. Its timer
 * clears that bit; movement and target selection exclude enemies there. */
enum DungeonRoomFlags {
    ROOM_HOLY_BEAM = 0x2,
};

#endif
