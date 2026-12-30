#include "shared/town_object.h"

#ifndef TOWN_EVENT_MOTION_MOVABLE_OBJECT_COLLISIONS_H
#define TOWN_EVENT_MOTION_MOVABLE_OBJECT_COLLISIONS_H
#include "town.h"

struct ObjectPosition;
struct SpriteFrameState;

#include "common.h"
#include "town/player/scene_action_setup.h"
#include "town/scene/collision.h"
#include "shared/position_query.h"
#include "shared/town_state.h"
struct Motion;

extern s32 selected_face_owner_flag_indices[];

s32 dispatch_town_object_contact_actions(TownObjectRecord *object, MovingCollider *collider, ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

#endif
