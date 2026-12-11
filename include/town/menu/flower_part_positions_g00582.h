#ifndef TOWN_MENU_FLOWER_PART_POSITIONS_G00582_H
#define TOWN_MENU_FLOWER_PART_POSITIONS_G00582_H
/* inferred-strong flower_part_positions_g00582; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AA910. */

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_views.h"
#include "shared/object_index_slots.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"

/* extern */
struct IntVector3;

/* extern */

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

/* extern */
#include "engine/node.h"

/* Functions defined in this translation unit. */
void present_flower_set(s32 initial_value);
struct TownObjectRecord;
void update_linked_part_position(struct TownObjectRecord *part, ObjectPosition *position, SpriteFrameState *unused);

#endif
