#ifndef TOWN_EVENT_OBJECT_SETUP_H
#define TOWN_EVENT_OBJECT_SETUP_H
#include "shared/town_object.h"
#include "shared/entity.h"

struct CollisionBounds;
struct SpriteFrameState;
struct Rec_D_800CFCB4;


void initialize_object_resources_and_state(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *state);
#include "town/event/object.h"

extern s32 town_resource_animation_tables[];
extern s32 town_resource_sprite_source[];
#endif
