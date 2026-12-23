#ifndef TOWN_MENU_FLOWER_PART_POSITIONS_G00582_H
#define TOWN_MENU_FLOWER_PART_POSITIONS_G00582_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_views.h"
#include "shared/object_index_slots.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"


struct IntVector3;

#include "engine/node.h"

/* Functions defined in this file. */
void present_flower_set(s32 initial_value);
struct TownObjectRecord;
void update_linked_part_position(struct TownObjectRecord *part, ObjectPosition *position, SpriteFrameState *unused_sprite);

#endif
