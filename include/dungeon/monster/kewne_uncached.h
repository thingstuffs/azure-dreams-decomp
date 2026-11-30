#ifndef DUNGEON_MONSTER_KEWNE_UNCACHED_H
#define DUNGEON_MONSTER_KEWNE_UNCACHED_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



struct ObjectNodeHeader;
void func_801753DC(struct ObjectNodeHeader *source, s16 *source_facing);

void update_jump_movement_and_landing(ActorRecord *jump, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_staged_movement_height_and_animation(ActorRecord *motion, ObjectPosition *velocity, SpriteFrameState *sprite, ActorRecord *actor);

void advance_kewne_uncached_leap_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *object, ActorRecord *actor);

extern u8 D_80151CA0[];
extern u8 D_8016FCA0[];

extern u8 kewne_uncached_ellipse_attack_rise_direction_frames[8];
extern u8 kewne_uncached_ellipse_attack_strike_direction_frames[8];
extern u8 kewne_uncached_leap_attack_direction_frames[];
extern u8 kewne_uncached_trail_attack_leap_direction_frames[];
extern u8 kewne_uncached_trail_attack_recover_direction_frames[];
extern u8 kewne_uncached_trail_attack_strike_direction_frames[];
#endif
