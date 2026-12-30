#ifndef TOWN_SCENE_SLOT_INITIALIZERS_H
#define TOWN_SCENE_SLOT_INITIALIZERS_H

#include "common.h"
#include "shared/town_object.h"

void init_big_brother_km_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite);
void init_little_brother_km_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                   struct SpriteFrameState *unused_sprite);
void init_hunter_52_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite);
void init_hunter_54_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite);
void init_hunter_56_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite);
void init_big_brother_km_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                     struct SpriteFrameState *sprite);
void init_little_brother_km_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                        struct SpriteFrameState *sprite);

#endif
