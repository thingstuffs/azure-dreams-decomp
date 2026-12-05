#ifndef TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G00563_H
#define TOWN_SHOP_POSITION_OBJECT_INITIALIZATION_G00563_H
/* Position object initialization declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A2ACC. */

#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/menu/window.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_projectile_views.h"
#include "engine/menu.h"

/* arg1 in create_item_object_at */
typedef struct S_800A027C_3 {
    u8 pad_00[0x8];
    s32 unk_08;
    s32 unk_0C;
    u8 pad_10[0xC];
    s16 unk_1C;
    s16 unk_1E;
} S_800A027C_3;

typedef struct S_800A027C_5 {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
    u8 unk_03;
} S_800A027C_5;

/* extern */
extern void *D_8009BC44;
void *allocate_list_node();
/* extern */
/* extern */
/* extern */
/* extern */
extern s32 item_effect_descriptor;

/* Functions defined in this translation unit. */
struct SpriteFrameState;

#endif
