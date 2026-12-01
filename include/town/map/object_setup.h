#ifndef TOWN_MAP_OBJECT_SETUP_H
#define TOWN_MAP_OBJECT_SETUP_H
#include "shared/town_object.h"
struct TownObjectRecord;

struct SpriteFrameState;

#include "town/map/state.h"
#include "town/map/effect.h"


void init_random_wander_object(void *object, ObjectPosition *position, struct SpriteFrameState *state);
void init_default_sprite_object(void *object, ObjectPosition *position, struct SpriteFrameState *state);
void init_directional_sprite_loop(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *state);

#endif
