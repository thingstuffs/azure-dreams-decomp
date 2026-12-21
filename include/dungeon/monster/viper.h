#ifndef DUNGEON_MONSTER_VIPER_H
#define DUNGEON_MONSTER_VIPER_H

#include "dungeon/monster/viper/effect.h"
#include "shared/sprite_frame_state.h"

void update_timed_effect_size_and_position(struct ViperTimedEffectBody *effect, ObjectPosition *position, SpriteFrameState *visual, ActorRecord *unused_actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void D_8015EA68(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 D_80162A7C[];
void D_80170A68(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 D_80174A74[];
extern u8 D_80174A8C[8];
extern u8 D_80174A94[8];

void *spawn_viper_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 part_value);
#endif
