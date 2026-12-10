#ifndef TOWN_MENU_INDEXED_EFFECT_VECTORS_G00583_H
#define TOWN_MENU_INDEXED_EFFECT_VECTORS_G00583_H
/* inferred-strong indexed_effect_vectors_g00583; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AAAE8. */

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "shared/dungeon_effect_views.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"

struct TownObjectRecord;

/* extern */
/* extern */
extern s32 item_effect_descriptor;
extern void D_800A8248(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused);
extern s32 town_target_height_offset;
#include "engine/node.h"

void follow_view_reference_or_retire(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused);

#endif
