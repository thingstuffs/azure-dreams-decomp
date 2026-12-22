#ifndef DUNGEON_EFFECT_ACTOR_MOTION_RENDERING_G00340_H
#define DUNGEON_EFFECT_ACTOR_MOTION_RENDERING_G00340_H
/* Actor motion rendering shared declarations. */

#include "dungeon/level/terrain_surface_height_api.h"
#include "common.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/actor/callback.h"

#include "dungeon/player/object/action_state.h"

#include "dungeon/actor/lifecycle.h"
#include "dungeon/effect.h"
extern ActorActionHandler actor_render_callbacks[];

/* Functions defined in this file. */
void update_pending_entity_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

#endif
