#ifndef DUNGEON_ACTOR_AWARENESS_H
#define DUNGEON_ACTOR_AWARENESS_H

/* Usual values (Manoeva has 2 and 4): when a monster in another room or in a corridor notices and forgets the player;
 * in the player's room it always notices unless it is blind. */
#define NOTICE_RANGE_TILES 3 /* nearer than this many tiles: it notices */
#define FORGET_RANGE_TILES 6 /* this many tiles or more: it forgets */

#endif
