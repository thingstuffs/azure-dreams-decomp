#ifndef SHARED_DUNGEON_STATUS_H
#define SHARED_DUNGEON_STATUS_H

/* g_dungeon_status: the global dungeon status block, read and written by the DUNGEON overlay and by
 * end_status_effect_message in the main executable. It is one object: much of the code reaches every field
 * from one base address. Nothing past offset 0x1F is accessed before the next object, so the size stops at
 * 0x20. It is declared larger than 16 bytes on purpose, as in the original. Field widths and signs follow the
 * accesses, with casts at the few uses that differ. Names claim only what the accesses show. */
/* Resident dungeon turn/activity work; floor runtime setup clears pending work and active references.
 * Player/actor/trap callbacks balance the activity counters; initialize_dungeon_floor_state resets floor turns. */
typedef struct DungeonGlobalStatus {
    /* 0x00 */ short turn_scale; /* turn/movement scale; reset_dungeon_runtime_state sets 0x100 */
    /* 0x02 */ unsigned short flags; /* dungeon activity/control bits; reset to zero on floor runtime initialization */
    /* 0x04 */ short movement_frames_left; /* remaining movement-frame counter; reset to zero with floor runtime state */
    /* 0x06 */ short monster_spawn_timer;            /* signedness not known */
    /* UNION: update_player_and_actor_turns compares the whole word of g_dungeon_status with its saved copy
     * and tests it against zero, and clears the two counters (parts.pending_movement_count,
     * parts.pending_action_count) one halfword at a time on the same status record. */
    /* 0x008 */ union {
        int word;
        struct {
            short pending_movement_count; /* outstanding movement work; incremented when a movement is queued */
            unsigned short pending_action_count; /* outstanding action work; balanced as item/actor actions begin and complete; unsigned by opposite-sign compile trial (161 unsigned value casts drop, 40 reads keep a signed cast) */
        } parts;
    } activity_counts; /* two counters sharing a word; the player turn controller tests the pair together when waiting for idle */
    /* 0x0C */ void *active_actor; /* currently selected/active actor pointer, or null after reset */
    /* 0x10 */ struct ObjectNodeHeader *pending_display_owner; /* node header of the actor/object whose display work is pending (bit 31 set while pending), or null */
    /* 0x014 */ struct {
        short pending_trap_count; /* outstanding trap work; cleared with the other activity counters */
        short unk_16;            /* never accessed */
    } trap_counts;
    /* 0x18 */ struct FloorMonsterSpawn *monster_spawn_table; /* the floor's sixteen monster-spawn pairs, selected by dungeon view setup */
    /* 0x1C */ short monster_count; /* live monster counter; reset to zero on floor runtime initialization */
    /* 0x1E */ unsigned short turn_counter; /* floor turn count, reset on floor setup and incremented by the player turn controller; 16-bit storage wraps */
} DungeonGlobalStatus;

/* DungeonGlobalStatus.pending_display_owner: every RAM address has this bit. Cleared in the pointer, it says that the owner's
 * display work is done, and the turn controller drops the owner. */
#define DISPLAY_OWNER_BUSY 0x80000000

/* DungeonGlobalStatus.flags. One turn: ACTORS_DUE, then ACTORS_CHOOSE, ACTORS_MOVE, ACTORS_DONE.
 * Not named: 0x20 (set while TURN_COUNT_DUE is used up) and 0x100 (set with the idle pose); nothing tests them alone. */
enum TurnFlags {
    TURN_PASS_BUSY = 0x1, /* set before each pass over the actors, cleared when all were visited and none has turn updates left; the player's next turn waits */
    TURN_COUNT_DUE = 0x2, /* the player acted: count the turn, its spawns and its regeneration */
    TURN_INPUT_HELD = 0x4, /* the player's input is ignored: something of this turn is still pending */
    TURN_PLAYER_STEP = 0x8, /* the player is walking to the next tile */
    TURN_PLAYER_ACTED = 0x10, /* the player's action was committed in this frame; timed tile effects count down */
    TURN_FAST = 0x80, /* run the turn without in-between frames */
    TURN_TIMED_EFFECT_DUE = 0x200, /* TURN_PLAYER_ACTED kept until the turn is over, for one timed effect; the next turn waits for it */
    TURN_PLAYER_ATTACK = 0x400, /* the player's attack, lift, throw or jump runs first; the actors wait */
    TURN_ACTORS_DUE = 0x800, /* the actors' turn follows */
    TURN_ACTORS_MOVE = 0x1000, /* the actors carry out their moves */
    TURN_ACTORS_CHOOSE = 0x2000, /* the actors choose their moves */
    TURN_ACTORS_DONE = 0x4000, /* the moves are finished */
};

extern DungeonGlobalStatus g_dungeon_status;
/* Set when a dungeon action event starts and cleared when its pending count is released. */
extern signed char dungeon_event_pending_flag;
/* g_dungeon_status.active_actor declared again as its own word: the troll targeted-action update clears and
 * tests it apart from the g_dungeon_status address it also takes, and the member form does not match. */
extern void *dungeon_status_active_actor_alias;

/* D_800814A8 remaining player-action count, also reached through the player owner.
 * This is a sparse counter view, with the original 0xA8 extent. */

#endif
