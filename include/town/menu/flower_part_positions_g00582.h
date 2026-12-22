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



typedef struct {
    u8 pad_00[0x72];
    s16 angle;
} Inner;

typedef struct {
    u8 pad_00[8];
    u16 *coords;
    u8 pad_0C[0x14];
    Inner inner;
} Object;


#include "engine/node.h"

/* Functions defined in this file. */
void present_flower_set(s32 initial_value);
struct TownObjectRecord;
void update_linked_part_position(struct TownObjectRecord *part, ObjectPosition *position, SpriteFrameState *unused_sprite);

#endif
