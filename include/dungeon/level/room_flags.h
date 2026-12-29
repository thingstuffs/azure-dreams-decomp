#ifndef DUNGEON_LEVEL_ROOM_FLAGS_H
#define DUNGEON_LEVEL_ROOM_FLAGS_H

/* Flag of a room made holy by use_item_to_make_room_holy. Actors not on the player's side cannot step into it from
 * outside, and select_creature_action_and_target picks no attack for a creature inside. The room's timer clears the
 * flag if the item was the Holy Bell. */
enum DungeonRoomFlags {
    ROOM_LINKED = 0x1, /* the generator joined the room to another; the room the player is in gets it too */
    ROOM_HOLY_BEAM = 0x2,
};

#endif
