#ifndef SHARED_DUNGEON_STATUS_H
#define SHARED_DUNGEON_STATUS_H

/* g_dungeon_status: the global dungeon status block, read and written by the DUNGEON overlay and by
 * end_actor_status_effect in the main executable. It is one object: much of the code reaches every field
 * from one base address. Nothing past offset 0x1F is accessed before the next object, so the size stops at
 * 0x20. It is declared larger than 16 bytes on purpose, as in the original. Field widths and signs follow the
 * accesses, with casts at the few uses that differ. Names claim only what the accesses show. */
/* Resident dungeon turn/activity work; floor runtime setup clears pending work and active references.
 * Player/actor/trap callbacks balance the activity counters; initialize_dungeon_floor_state resets floor turns. */
typedef struct DungeonGlobalStatus {
    /* 0x00 */ short turn_scale; /* turn/movement scale; reset_dungeon_runtime_state sets 0x100 */
    /* 0x02 */ unsigned short flags; /* dungeon activity/control bits; reset to zero on floor runtime initialization */
    /* 0x04 */ short movement_frames_left; /* remaining movement-frame counter; reset to zero with floor runtime state */
    /* 0x06 */ short monster_spawn_timer;            /* turns until the next monster may appear, on floors with rooms: when it falls below 0 it is set to 32 to 63 and a spawn is tried */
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
    /* 0x0C */ void *active_actor; /* currently selected/active actor pointer, or a node or effect that holds back the turns, null when none does, or ACTIVE_ACTOR_HELD_FOR_SCENE */
    /* 0x10 */ struct ObjectNodeHeader *pending_display_owner; /* node header of the actor/object whose display work is pending (bit 31 set while pending), the same without bit 31 when that is done (DISPLAY_OWNER_DONE), or null */
    /* 0x014 */ struct {
        short pending_trap_count; /* outstanding trap work; cleared with the other activity counters */
        short unk_16;            /* never accessed */
    } trap_counts;
    /* 0x18 */ struct FloorMonsterSpawn *monster_spawn_table; /* the floor's sixteen monster-spawn pairs, selected by dungeon view setup */
    /* 0x1C */ short monster_count; /* live monster counter; reset to zero on floor runtime initialization */
    /* 0x1E */ unsigned short turn_counter; /* floor turn count, reset on floor setup and incremented by the player turn controller; 16-bit storage wraps */
} DungeonGlobalStatus;

/* The mark in DungeonGlobalStatus.pending_display_owner. Every RAM address of the game has bit 31 set, so the plain address
 * of the owner says that its display work is still running (busy), and the address without the bit that the work is done;
 * the turn controller then drops the owner. DISPLAY_OWNER_DONE gives the owner without the bit. */
/* Bit 31 marks a busy display owner. The mask assumes unsigned long can hold the pointer. */
#define DISPLAY_OWNER_BUSY 0x80000000UL
#define DISPLAY_OWNER_DONE(owner) ((struct ObjectNodeHeader *)((unsigned long)(owner) & ~DISPLAY_OWNER_BUSY))
#define DISPLAY_OWNER_IS_DONE(owner) ((int)(owner) > 0) /* neither busy nor null */

/* DungeonGlobalStatus.active_actor: no actor, but not free either; the turn controller does its turn work only while the member
 * is null. Set when floor 40 is made for the last fight and held for the opening talk. That is queued on Beldo's first update
 * without a pending action, and its script calls begin_multi_form_ring_script, which clears the member. The controller's
 * reset after 901 updates without any change would clear it first only if a playback or a pending action kept the talk back that long. */
#define ACTIVE_ACTOR_HELD_FOR_SCENE ((void *)1)

/* DungeonGlobalStatus.flags. One turn: ACTORS_DUE, then ACTORS_CHOOSE, ACTORS_MOVE, ACTORS_DONE.
 * Not named: 0x100, set with the idle pose; nothing tests it alone. */
enum TurnFlags {
    TURN_PASS_BUSY = 0x1, /* set before each pass over the actors, cleared when all were visited and none has turn updates left; the player's next turn waits */
    TURN_COUNT_DUE = 0x2, /* the player acted: count the turn, its spawns and its regeneration */
    TURN_INPUT_HELD = 0x4, /* the player's input is ignored: something of this turn is still pending */
    TURN_PLAYER_STEP = 0x8, /* the player is walking to the next tile */
    TURN_PLAYER_ACTED = 0x10, /* the player's action was committed in this frame; timed tile effects count down */
    TURN_COUNTED = 0x20, /* set when TURN_COUNT_DUE is used up, cleared with TURN_PLAYER_ACTED; nothing tests it alone */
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

/* Limits on DungeonGlobalStatus.monster_count when adding monsters to a floor. */
enum FloorMonsterLimit {
    FLOOR_MONSTER_LIMIT = 0x20, /* Most monsters that a floor holds at once */
    FLOOR_MONSTER_OVER_LIMIT = 0x21, /* Trim a den request if the proposed count reaches the first disallowed total */
};

/* Index mask for DungeonGlobalStatus.monster_spawn_table. */
enum FloorSpawnIndex {
    FLOOR_SPAWN_INDEX_MASK = 0xF, /* Select one of the sixteen species and level pairs for the current floor */
};

#endif
