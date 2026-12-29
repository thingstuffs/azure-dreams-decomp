#ifndef SHARED_ACTOR_ACTION_FLAGS_H
#define SHARED_ACTOR_ACTION_FLAGS_H

/* The action word at +0x46 is separate from the callback flags at +0x98. Selection sets the pending bit. The shared
 * tile movement routine clears it on arrival for actors on the player's side. The low 14 bits select the turn
 * action. */
#define ACTOR_ACTION_PENDING 0x8000
#define ACTOR_ACTION_CLEAR_PENDING_MASK 0x7FFF
#define ACTOR_ACTION_CODE_MASK 0x3FFF
#define ACTOR_ACTION_AUTOMATIC 0x4000 /* chosen by the actor's own turn logic, not ordered from the menu */

/* FamiliarRecord.action_flags & ACTOR_ACTION_CODE_MASK: what the actor does in its turn. */
enum TurnActionCode {
    TURN_ACTION_NONE = 0, /* Leave the familiar without a pending command */
    TURN_ACTION_ABILITY_1 = 1,
    TURN_ACTION_ABILITY_2 = 2,
    TURN_ACTION_ABILITY_3 = 3,
    TURN_ACTION_UNUSED = 4, /* the familiar menu never offers it; some switches list it beside default */
    TURN_ACTION_COMBINED_1 = 5,
    TURN_ACTION_COMBINED_2 = 6,
    TURN_ACTION_COMBINED_3 = 7,
    TURN_ACTION_ATTACK = 8,
    TURN_ACTION_SPECIAL = 9,
    TURN_ACTION_SPECIAL_2 = 0xA,
    TURN_ACTION_MOVE = 0xB,
    TURN_ACTION_WAIT = 0xC,
};

#endif
