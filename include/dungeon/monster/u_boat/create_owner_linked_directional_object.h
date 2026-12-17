#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#ifndef MODULE_DUNGEON_OVL_D5B0B8_H
#define MODULE_DUNGEON_OVL_D5B0B8_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "engine/node.h"
#include "engine/node/allocation.h"

#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/effect/tracked_sprite.h"

struct OwnerFacingEffectBody;
void D_800D5594(struct OwnerFacingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
#include "shared/view_direction_depth_data.h"
extern u8 u_boat_linked_effect_direction_frames[];

/* Creates an owner-linked object with copied position and direction-adjusted sprite data. */
#endif
