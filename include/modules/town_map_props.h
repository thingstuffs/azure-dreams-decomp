#ifndef MODULE_TOWN_MAP_PROPS_H
#define MODULE_TOWN_MAP_PROPS_H

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

struct LitMeshSprite;
struct SpriteSourceEntry;

struct EventToriInBody;
struct EventToriChildBody;
struct ObjectPosition;
#include "town/map/state.h"
#include "town/map/effect.h"
#include "sdk/memory.h"
void advance_actor_animation_pose(struct TownObjectRecord *actor, struct ObjectPosition *pose, SpriteFrameState *animation);
#include "town/person.h"
/* The caller's historical short arguments are explicit casts in its body.
 * The grid helper's third argument is passed by retail and unused by it. */
#endif
