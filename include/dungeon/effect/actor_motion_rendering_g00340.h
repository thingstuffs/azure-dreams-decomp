#ifndef DUNGEON_EFFECT_ACTOR_MOTION_RENDERING_G00340_H
#define DUNGEON_EFFECT_ACTOR_MOTION_RENDERING_G00340_H
/* Actor motion rendering shared declarations. */

#include "common.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/actor/callback.h"

#include "dungeon/player/object/action_state.h"

#include "dungeon/actor/lifecycle.h"
extern ActorCallback actor_render_callbacks[];
extern void apply_monster_koyaw_data(void *, void *); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern s16 sample_terrain_surface_height(u16, u16, s16);

/* Functions defined in this translation unit. */
void update_pending_entity_action(ActorRecord *actor, ObjectPosition *update_arg1, SpriteFrameState *update_arg2, ActorRecord *entity);
void update_actor_motion_and_rendering(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *render);

#endif
