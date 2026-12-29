#ifndef DUNGEON_PLAYER_FAMILIAR_DEPLOYMENT_OVERLAY_H
#define DUNGEON_PLAYER_FAMILIAR_DEPLOYMENT_OVERLAY_H

#include "common.h"
#include "shared/sprite_frame_state.h"

/* Body initialized by the owner-state creator and advanced by the shared familiar callback. */
typedef struct FamiliarDeploymentOverlayBody {
    SpriteFrameState *owner_sprite;
    s16 mode;
    s16 ticks_left;
    s16 overlay_variant;
} FamiliarDeploymentOverlayBody;

/* FamiliarDeploymentOverlayBody.overlay_variant controls how the overlay ends. */
enum DeploymentOverlayVariant {
    DEPLOY_OVERLAY_SHRINK_ON_SAVE = 0, /* Dim while waiting and shrink when the owner starts the save animation */
    DEPLOY_OVERLAY_REMOVE_ON_SAVE = 1, /* Remove the overlay at once when the owner starts the save animation */
};

struct ObjectPosition;
struct SpriteFrameState;

#endif
