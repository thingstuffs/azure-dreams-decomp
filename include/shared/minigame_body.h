#ifndef SHARED_MINIGAME_BODY_H
#define SHARED_MINIGAME_BODY_H
/* Exact access views shared across registered binary consumers. */
/* Minigame progress stage and elapsed time, retained as two signed halves. */
typedef struct MinigameProgressPair16 {
    short lap_count;
    short checkpoint_index;
} MinigameProgressPair16;

/* The shop display stores three panel nodes before its timing and score fields. */
struct RisingScorePanelNode;
typedef struct TownScoreCounterView {
    struct RisingScorePanelNode *panels[3];
    short state;
    short timer;
    short index;
    short completed;
    short score;
    unsigned short counter;
    short area;
    unsigned short flags;
} TownScoreCounterView;

#endif
