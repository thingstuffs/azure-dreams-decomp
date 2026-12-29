#ifndef SHARED_MINIGAME_BODY_H
#define SHARED_MINIGAME_BODY_H
/* Progress on the course of a minigame as two signed halves: the laps done and the next waypoint of the lap. */
typedef struct MinigameProgressPair16 {
    short lap_count;
    short checkpoint_index;
} MinigameProgressPair16;

#endif
