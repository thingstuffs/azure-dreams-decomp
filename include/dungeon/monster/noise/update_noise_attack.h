#ifndef DUNGEON_MONSTER_NOISE_UPDATE_NOISE_ATTACK_H
#define DUNGEON_MONSTER_NOISE_UPDATE_NOISE_ATTACK_H
#include "engine/scene.h"
#include "common.h"
#include "dungeon/monster/noise/behavior.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"

#include "dungeon/monster/noise/attack_particle.h"

#include "dungeon/effect/sprite/directional_depth_bias.h"
extern u8 noise_attack_direction_frames[];
extern u8 noise_particle_frames;
void update_noise_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
#endif
