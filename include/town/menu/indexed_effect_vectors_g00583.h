#ifndef TOWN_MENU_INDEXED_EFFECT_VECTORS_G00583_H
#define TOWN_MENU_INDEXED_EFFECT_VECTORS_G00583_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_views.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"

struct TownObjectRecord;



extern void D_800A8248(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused);
extern s32 town_target_height_offset;
#include "engine/node.h"

void follow_view_reference_or_retire(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite);

#endif
