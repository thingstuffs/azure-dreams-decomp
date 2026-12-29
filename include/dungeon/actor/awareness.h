#ifndef DUNGEON_ACTOR_AWARENESS_H
#define DUNGEON_ACTOR_AWARENESS_H

/* Usual values (Manoeva has 2 and 4): when a monster in another room or in a corridor notices and forgets the player;
 * in the player's room it always notices unless it is blind. */
#define NOTICE_RANGE_TILES 3 /* nearer than this many tiles: it notices */
#define FORGET_RANGE_TILES 6 /* this many tiles or more: it forgets */

/* Exclusive tile distance for a sleeping monster’s wake roll outside a shared room. */
enum WakeRange {
    WAKE_RANGE_TILES = 2, /* Allow a wake roll below this distance or anywhere in the same valid room */
};

/* The masked random draw decides whether proximity ends STATUS_SLEEP. */
enum SleepWakeRoll {
    SLEEP_WAKE_ROLL_MASK = 7, /* One chance in eight to wake while the player is in the room or close by */
};

#endif
