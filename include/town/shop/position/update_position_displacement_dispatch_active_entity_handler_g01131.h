#ifndef TOWN_SHOP_POSITION_UPDATE_POSITION_DISPLACEMENT_DISPATCH_ACTIVE_ENTITY_HANDLER_G01131_H
#define TOWN_SHOP_POSITION_UPDATE_POSITION_DISPLACEMENT_DISPATCH_ACTIVE_ENTITY_HANDLER_G01131_H
#include "sdk/libc.h"
#include "town/shop/item_lookup.h"
#include "sdk/libgte.h"
#include "engine/window.h"

struct SpriteFrameState;
/* Update position displacement dispatch active entity handler. Shared declarations. */

#include "common.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "shared/dungeon_delay_views.h"
#include "shared/slus_callbacks.h"


struct SceneCollider;


struct ObjectNodeHeader *create_animated_menu_ring(ObjectPosition *origin);
struct TownPlayerRecord;
#include "engine/node.h"


void set_packed_2bit_flag(s32 field_index, s32 flag);

void func_80042640(void *obj, s16 monsterId);

#include "town/data.h"

/* Shared import declarations; data casts preserve each measured view. */

#include "town/shop/position.h"
#include "slus.h"

#endif
