#include "shared/town_object.h"

#ifndef TOWN_EVENT_ACTOR_SCRIPT_MOTION_G00549_H
#define TOWN_EVENT_ACTOR_SCRIPT_MOTION_G00549_H
#include "town.h"

struct ObjectPosition;
struct SpriteFrameState;

#include "common.h"
#include "town/player/scene_action_setup.h"
#include "town/scene/collision.h"
#include "shared/position_query.h"
#include "shared/town_state.h"
struct Actor;
struct Motion;
struct Subject;

extern s32 selected_face_owner_flag_indices[];
extern void actor_surface_callback_address(TownObjectRecord *actor, MovingCollider *subject, ObjectPosition *motion, struct SpriteFrameState *context);


s32 dispatch_town_object_contact_actions(TownObjectRecord *object, MovingCollider *owner, ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
