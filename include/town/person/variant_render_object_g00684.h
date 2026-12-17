#ifndef TOWN_PERSON_VARIANT_RENDER_OBJECT_G00684_H
#define TOWN_PERSON_VARIANT_RENDER_OBJECT_G00684_H
/* shared declarations for variant render object. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800CE070, CL:town/func_800CE380, CL:town/func_800CE408, PD:town/engine:800D68B0. */

#include "common.h"
#include "town/person/object_setup.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082D58.h"
#include "shared/vector.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "engine/node/allocation.h"
#include "town/person/position.h"
#include "engine/node.h"

struct Rec_D_800CFCB4;


struct Rec_D_80082E80;

struct IntVector3;

/* extern (function symbol used as callback) */



extern void D_800CBAAC(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

extern void *variant_object_sprite_sources[];

/* Functions defined in this translation unit. */
void update_entity_relative_position(TownObjectRecord *entity, struct ObjectPosition *out_pos);
void invoke_object_handler(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
#include "town/person.h"

#endif
