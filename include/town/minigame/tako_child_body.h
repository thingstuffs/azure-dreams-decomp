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
    /* 0x50 */ s16 state;
    /* 0x52 */ u16 timer;
    /* 0x54 */ s16 deflect_count; /* deflections of this target's projectiles; while it reads 9 the projectile in
                                 * flight shows a per-column effect, and the tenth deflection adds 10 points */
    /* 0x56 */ s16 column_index;
    /* 0x58 */ u16 flags; /* 0x1: set on each update of its live projectile or hit sparks, cleared when they are
                         * removed; 0x2: set on each update of a deflected projectile, cleared by update_tako_target;
                         * 0x4: set while the projectile's wind-up timer reads 0x10, cleared on its other wind-up updates */
} TakoChildBody;

/* A target node as the minigame state keeps it: initialize_tako_minigame stores each allocated node in
 * TakoMinigameState.objects[] and fills its body; update_tako_minigame reads and restarts the bodies. */
typedef struct TakoChildNode {
    ObjectNodeHeader header;
    TakoChildBody body;
} TakoChildNode;

#endif
