#ifndef SHARED_MINIGAME_BODY_H
#define SHARED_MINIGAME_BODY_H
/* Progress on the course of a minigame as two signed halves: the laps done and the next waypoint of the lap. */
typedef struct MinigameProgressPair16 {
    short lap_count;
    short checkpoint_index;
} MinigameProgressPair16;

/* Controller of the old Tako minigame: the nodes of its three targets come first, then its timing and score fields. */
struct RisingScorePanelNode;
typedef struct TownScoreCounterBody {
    struct RisingScorePanelNode *targets[3];
    short state;
    short timer;
    short round;
    short shots_launched;
    short score;
    unsigned short press_ticks;
    short timing_pattern;
    unsigned short flags;
} TownScoreCounterBody;

#endif
