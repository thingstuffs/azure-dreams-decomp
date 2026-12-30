#ifndef SHARED_ACTION_LOG_CODES_H
#define SHARED_ACTION_LOG_CODES_H

/* ActionLogHeader.flags, also reached as system_update_flags. */
enum ActionLogFlags {
    LOG_PLAYBACK = 0x1, /* the log or a script gives the player's actions; nothing is recorded */
    LOG_RESTORE = 0x2, /* saved state is being put back: nothing is drawn, actions run fast and the floor is built from the saved seed */
    LOG_DEMO_FLOOR = 0x4, /* floor shown by itself: the camera turns slowly and any button leaves */
    LOG_SCRIPTED_SCENE = 0x8, /* scripted scene: turns are not counted */
    LOG_SCRIPT_ENDED = 0x10, /* the script of the scene ran out */
};

/* ActionLogEntry.action: a code in the upper five bits, in the lower three the direction of the actor given (the
 * player, or the familiar a command is for). For walking, waiting, attacking, lifting, putting down and hatch turns
 * the payload counts repeats; for items and familiars it holds a value in bits 0-4 and a familiar's index in bits
 * 5-6, of which only bit 5 is recorded; the recorder also sets bit 7. */
#define LOG_ACTION_CODE_MASK 0xF8
#define LOG_VALUE_MASK 0x1F     /* the item slot, or the behavior or action chosen for the familiar */
#define LOG_FAMILIAR_MASK 0x60  /* which familiar */
#define LOG_FAMILIAR_SHIFT 5
#define LOG_DIRECTION_MASK 0x7  /* LOG_ACTION_FAMILIAR_FACING and _FORMATION: a direction in place of the value */
#define LOG_SCRIPT_VALUE_MASK 0x7F /* LOG_ACTION_CALL_HANDLER: the index of the routine; LOG_ACTION_POSE: how many frames */
enum ActionLogCode {
    LOG_ACTION_MOVE = 0x08,
    LOG_ACTION_WAIT = 0x10,
    LOG_ACTION_ATTACK = 0x18,
    LOG_ACTION_LIFT = 0x20,
    LOG_ACTION_PUT_DOWN = 0x28,
    LOG_ACTION_JUMP_OR_THROW = 0x30,
    LOG_ACTION_LEAVE_ITEM = 0x40,
    LOG_ACTION_USE_ITEM = 0x48, /* the next entry's payload is the target item */
    LOG_ACTION_USE_ON_FAMILIAR = 0x50,
    LOG_ACTION_HOLD_ITEM = 0x58,
    LOG_ACTION_HATCH_TURN = 0x60, /* the egg held is worn by 1 to 4 and a turn passes; it hatches at 0 */
    LOG_ACTION_FAMILIAR_CALL = 0x68,
    LOG_ACTION_FAMILIAR_FACING = 0x70,
    LOG_ACTION_FAMILIAR_BEHAVIOR = 0x78,
    LOG_ACTION_FAMILIAR_ACTION = 0x80,
    LOG_ACTION_FAMILIAR_RETURN = 0x88,
    LOG_ACTION_FAMILIAR_FORMATION = 0x90,
    LOG_ACTION_FREE_OR_RETURN = 0x98,
    LOG_ACTION_FUSE_FAMILIARS = 0xA0,
    LOG_ACTION_HATCH_STOP = 0xA8, /* hatching stops; on playback any entry but HATCH_TURN stops it */
    LOG_ACTION_POSE = 0xC8, /* scripts: hold a pose for payload frames */
    LOG_ACTION_JUMP_BACK = 0xD0, /* scripts: add the signed payload to the cursor; the Beldo scripts hold -1, which repeats the entry before */
    LOG_ACTION_CALL_HANDLER = 0xD8, /* scripts: call actor_command_handlers[payload & 0x7F] */
    /* Steps of scripted scenes. move_player_forward changes the frames, the tiles moved or the time. */
    LOG_ACTION_MOVE_IN_PLACE = 0xE0, /* put-down frames, then the tile advance is undone */
    LOG_ACTION_MOVE_BACK = 0xE8,
    LOG_ACTION_MOVE_FAST = 0xF0,
    LOG_ACTION_MOVE_WAKE = 0xF8, /* a fast step with a wake request */
};

/* The three routines a script can call by number: remove_non_party_actors, link_pending_actor_nodes and mark_selfi_actors. */
extern void (*actor_command_handlers[3])(void);

#endif
