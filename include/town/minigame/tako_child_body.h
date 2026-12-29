#ifndef TOWN_MINIGAME_TAKO_CHILD_BODY_H
#define TOWN_MINIGAME_TAKO_CHILD_BODY_H

#include "common.h"
#include "town/scene/collision.h"
#include "shared/object_node.h"

/* Body of a Tako target: initialize_tako_minigame allocates three and installs update_tako_target, which throws the
 * projectiles (TakoProjectileBody) that keep the target in their first word. */
typedef struct TakoChildBody {
    /* 0x00 */ struct TakoMinigameState *parent; /* the minigame state */
    /* 0x04 */ SceneCollider scene;
    /* 0x1C */ u8 pad_1C[0x30];
    /* 0x4C */ const u8 *interaction_script;
    /* 0x50 */ s16 state; /* enum TakoTargetState */
    /* 0x52 */ s16 timer;
    /* 0x54 */ s16 deflect_count; /* deflections of this target's projectiles; while it reads 9 the projectile in
                                 * flight shows a per-column effect, and the tenth deflection adds 10 points */
    /* 0x56 */ s16 throw_index;
    /* 0x58 */ u16 flags; /* enum TakoTargetFlag */
} TakoChildBody;

/* A target node as the minigame state keeps it: initialize_tako_minigame stores each allocated node in
 * TakoMinigameState.targets[] and fills its body; update_tako_minigame waits for the first one to be ready, shuffles
 * their throws and sends them away at the end. */
typedef struct TakoChildNode {
    ObjectNodeHeader header;
    TakoChildBody body;
} TakoChildNode;

/* Owner state of the three-target tako shuffle minigame (the body of the node initialize_tako_minigame
 * allocates and gives update_tako_minigame). */
typedef struct TakoMinigameState {
    /* 0x00 */ struct TakoChildNode *targets[3]; /* the three target nodes */
    /* 0x0C */ s16 state; /* enum TakoGameState */
    /* 0x0E */ s16 timer;
    /* 0x10 */ s16 round;
    /* 0x12 */ s16 shots_launched;
    /* 0x14 */ s16 score;
    /* 0x16 */ u16 press_ticks;
    /* 0x18 */ s16 timing_pattern;
    /* 0x1A */ u16 flags; /* enum TakoGameFlag */
} TakoMinigameState;

/* Body of a tako projectile. update_tako_target fills one from the target's timing table while the minigame state's
 * TAKO_GAME_THROW is set, and create_tako_projectile copies it into a new node, the only one that installs
 * update_tako_shot: phase 1 accelerates it along X; close to the player the minigame press_ticks
 * decides between a deflection (3 to 5: two points, and ten more on the tenth deflection for that target) and a
 * one-point hit (6 to 9), and a projectile that gets past (X at or below 0x427FFFF) bursts instead. */
typedef struct TakoProjectileBody {
    /* 0x00 */ struct TakoChildBody *target; /* the target that threw it; the updater sets and clears the target's flags */
    /* 0x04 */ s32 velocity_x; /* added to the position's X in the flight phases (1 and 3); a deflection sets it to
                              * 0x180000 and a one-point hit hands it to the sparks */
    /* 0x08 */ s32 acceleration_x; /* added to velocity_x each phase-1 update */
    /* 0x0C */ s16 phase; /* 0 wind-up, 1 flight, 2 and 4 particle bursts, 3 flight after a deflection, 0xFF removal */
    /* 0x0E */ s16 timer; /* ticks left in the wind-up and burst phases */
    /* 0x10 */ u16 flags; /* TAKO_SHOT_ANSWERED */
} TakoProjectileBody;

/* Body of the two shrinking sprites a one-point hit leaves: update_tako_shot creates them
 * and installs drift_and_shrink_reaction_effect, the only one to do so, which moves them by drift_x and keeps the
 * target's live-projectile flag set until they have shrunk away. */
typedef struct TakoHitSparkBody {
    /* 0x00 */ struct TakoChildBody *target; /* the target of the projectile that left them */
    /* 0x04 */ s32 drift_x; /* the projectile's velocity_x when it was hit, added to X each update */
} TakoHitSparkBody;

#endif
