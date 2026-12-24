#ifndef TOWN_MENU_WASHED_DISH_EFFECTS_G00584_H
#define TOWN_MENU_WASHED_DISH_EFFECTS_G00584_H

#include "common.h"
#include "shared/object_flags.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
struct SpriteFrameState;


#include "engine/node.h"
#include "town/menu.h"
extern s32 washed_dish_sprite_indices[3];

extern s32 dish_counter;
extern SpritePartCommand washed_dish_sprite_sources[];

/* Functions defined in this file. */
void select_washed_dish_record_or_retire(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
s32 washed_dish_suu_set(s32 new_count);
s32 washed_dish_suu_inc(void);

#endif
