#ifndef DUNGEON_OVL_7F511800_P01_H
#define DUNGEON_OVL_7F511800_P01_H
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/system.h"
#include "engine/graphics.h"







void select_sprite_entry(void *object_data, s16 table_index, s16 entry_index);

#include "dungeon/monster/unicorn.h"
extern u8 unicorn_attack_launch_direction_frames[];
extern u8 unicorn_attack_strike_direction_frames[];
extern u8 unicorn_attack_landing_direction_frames[];
void advance_unicorn_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
#endif
