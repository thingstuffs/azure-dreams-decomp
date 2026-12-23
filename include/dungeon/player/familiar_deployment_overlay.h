#ifndef DUNGEON_PLAYER_FAMILIAR_DEPLOYMENT_OVERLAY_H
#define DUNGEON_PLAYER_FAMILIAR_DEPLOYMENT_OVERLAY_H

#include "common.h"
#include "shared/sprite_frame_state.h"

/* Body initialized by the owner-state creator and advanced by the shared familiar callback. */
typedef struct FamiliarDeploymentOverlayBody {
    SpriteFrameState *owner_sprite;
    s16 mode;
    s16 ticks_left;
    s16 animation_index;
} FamiliarDeploymentOverlayBody;

struct ObjectPosition;
struct SpriteFrameState;

/* update_familiar_deployment_overlay at 0x80093A94. */
void dungeon_familiar_deploy_update_address(struct FamiliarDeploymentOverlayBody *, struct ObjectPosition *, struct SpriteFrameState *);

#endif
