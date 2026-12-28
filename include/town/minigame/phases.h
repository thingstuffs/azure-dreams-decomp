#ifndef TOWN_MINIGAME_PHASES_H
#define TOWN_MINIGAME_PHASES_H

/* Phases and flags of the mole game and of the tako game. The older versions of the two games in the
 * development area count and mark their states in the same way. */

/* MoleGameController.state */
enum MoleGameState {
    MOLE_GAME_ROUND = 0,          /* thirty moles */
    MOLE_GAME_SURVIVAL = 1,       /* goes on for as long as no mole gets away */
    MOLE_GAME_BEGIN_SURVIVAL = 2, /* shows its title */
    MOLE_GAME_END = 3,            /* the finish label, then the result */
    MOLE_GAME_WAIT_SURVIVAL = 4,
    MOLE_GAME_REMOVE = 5
};

/* MoleGameController.flags */
enum MoleGameFlag {
    MOLE_GAME_MOLE_ALIVE = 1, /* every mole sets it on each update, the controller clears it */
    MOLE_GAME_OVER = 2,       /* the counters, labels and the tile go */
    MOLE_GAME_NONE_MISSED = 4 /* set at the start, cleared by the first mole that leaves without a hit */
};

/* MoleActorBody.flags */
#define MOLE_CAN_BE_HIT 2

/* MoleActorBody.phase. The mole digs in three straight pieces to its hole, comes up and leaves. */
enum MolePhase {
    MOLE_BEGIN = 0,
    MOLE_TUNNEL_1 = 1,
    MOLE_TUNNEL_2 = 2,
    MOLE_TUNNEL_3 = 3,
    MOLE_RISE = 4,
    MOLE_PEEP = 5,      /* one time in eight it first comes up only part of the way */
    MOLE_PEEP_BACK = 6, /* and goes down again */
    MOLE_UP = 7,        /* can be hit */
    MOLE_LEAVE = 8,
    MOLE_HIT = 9
};

/* TakoMinigameState.state */
enum TakoGameState {
    TAKO_GAME_BEGIN = 0,
    TAKO_GAME_WAIT_TARGETS = 1, /* until the first target is TAKO_TARGET_READY */
    TAKO_GAME_ROUNDS = 2,       /* ten rounds of three projectiles */
    TAKO_GAME_END = 3,          /* waits for the last projectile and sends the targets away */
    TAKO_GAME_FADE = 4,         /* the colour of the player eases back; until the targets are gone */
    TAKO_GAME_RESULT = 5
};

/* TakoMinigameState.flags */
enum TakoGameFlag {
    TAKO_GAME_THROW = 1,        /* the targets throw on this update */
    TAKO_GAME_TARGET_ALIVE = 2, /* every target sets it on each update, the controller clears it on updates that run to its end */
    TAKO_GAME_SHOT_ALIVE = 4,   /* set with it by a target whose projectile or hit sparks are still there */
    TAKO_GAME_OVER = 8          /* the counters, labels and the tile go */
};

/* TakoChildBody.state */
enum TakoTargetState {
    TAKO_TARGET_COME_UP = 0, /* out of the ground */
    TAKO_TARGET_READY = 1,
    TAKO_TARGET_WAIT = 2, /* before it leaves */
    TAKO_TARGET_SINK = 3, /* back into the ground */
    TAKO_TARGET_REMOVE = 4
};

/* TakoChildBody.flags */
enum TakoTargetFlag {
    TAKO_TARGET_SHOT_ALIVE = 1, /* its projectile or the sparks of a hit are still there */
    TAKO_TARGET_DARKEN = 2,     /* set by a deflected projectile as it flies and bursts: the colour goes down by one while its red is not zero */
    TAKO_TARGET_THROWING = 4    /* set while its projectile's wind-up timer reads 16: shows the throwing picture */
};

/* TakoProjectileBody.flags */
#define TAKO_SHOT_ANSWERED 4 /* already deflected or hit */

/* TakoProjectileBody.phase */
enum TakoProjectilePhase {
    TAKO_SHOT_WIND_UP = 0,
    TAKO_SHOT_FLIGHT = 1,
    TAKO_SHOT_BURST = 2,
    TAKO_SHOT_DEFLECTED = 3, /* flight after a deflection */
    TAKO_SHOT_DEFLECTED_BURST = 4,
    TAKO_SHOT_REMOVE = 0xFF
};

#endif
