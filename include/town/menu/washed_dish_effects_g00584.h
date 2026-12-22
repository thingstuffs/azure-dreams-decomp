#ifndef TOWN_MENU_WASHED_DISH_EFFECTS_G00584_H
#define TOWN_MENU_WASHED_DISH_EFFECTS_G00584_H

#include "common.h"
#include "shared/object_flags.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
struct SpriteFrameState;

typedef struct {
    s32 words[3];
} TownRecord;

#include "engine/node.h"
#include "town/menu.h"
extern s32 washed_dish_sprite_indices[3];

extern s32 dish_counter;
extern TownRecord washed_dish_sprite_sources[];

/* Functions defined in this file. */
void select_washed_dish_record_or_retire(TownObjectRecord *object, ObjectPosition *check_context, SpriteFrameState *record_holder);
s32 washed_dish_suu_set(s32 new_count);
s32 washed_dish_suu_inc(void);

#endif
