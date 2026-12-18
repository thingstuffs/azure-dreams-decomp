#ifndef TOWN_SHOP_POSITION_UPDATE_POSITION_DISPLACEMENT_DISPATCH_ACTIVE_ENTITY_HANDLER_G01131_H
#define TOWN_SHOP_POSITION_UPDATE_POSITION_DISPLACEMENT_DISPATCH_ACTIVE_ENTITY_HANDLER_G01131_H
#include "sdk/libc.h"
#include "town/shop/item_lookup.h"
#include "sdk/libgte.h"
#include "engine/window.h"

struct SpriteFrameState;
/* Update position displacement dispatch active entity handler. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800A1A60, CL:town/func_800A1D2C, CL:town/func_800A1D60. */

#include "common.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "records/Rec_D_800CFCB4.h"
#include "shared/town_object.h"
#include "shared/dungeon_delay_views.h"
#include "shared/slus_callbacks.h"


struct SceneCollider;

struct PackedTownEntry {
    s32 word0;
    s32 word4;
    s8 byte8;
    s8 byte9;
} __attribute__((packed));



typedef struct S_800423C0_Src S_800423C0_Src;

typedef struct S_800423C0_Obj S_800423C0_Obj;


void D_8009EE9C(TownObjectRecord *, struct SceneCollider *, ObjectPosition *, struct SpriteFrameState *);
/* arg1 in start_slot_entity_move_toward_view */
void D_8009EF88(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);
/* arg2 in bob_entity_and_wait_for_event */
struct ObjectNodeHeader *create_animated_menu_ring(ObjectPosition *source);
struct TownPlayerRecord;
extern void D_800935BC(struct TownPlayerRecord *, ObjectPosition *, struct SpriteFrameState *);
#include "engine/node.h"
extern void D_8009F2A8(TownObjectRecord *, struct SceneCollider *, ObjectPosition *, struct SpriteFrameState *);

void *get_mode_table_entry(s32 mode); /* The result is used as a pointer; the definition returns an integer. */

void func_8003E188(s32 field_index, s32 flag);

void func_80042640(void *obj, s16 monsterId);

#include "town/data.h"

/* Shared import declarations; data casts preserve each measured view. */

#include "town/shop/position.h"
#include "slus.h"

#endif
