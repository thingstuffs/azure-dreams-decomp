#ifndef DUNGEON_MONSTER_VIPER_H
#define DUNGEON_MONSTER_VIPER_H

#include "dungeon/monster/viper/effect.h"
#include "shared/sprite_frame_state.h"

void update_timed_effect_size_and_position(struct ViperTimedEffectBody *effect, ObjectPosition *position, SpriteFrameState *visual, void *unused_actor);

extern u8 D_8015EA68[];
extern u8 D_80162A7C[];
extern u8 D_80170A68[];
extern u8 D_80174A74[];
extern u8 D_80174A8C[8];
extern u8 D_80174A94[8];

#endif
