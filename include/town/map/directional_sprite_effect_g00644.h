#ifndef TOWN_MAP_DIRECTIONAL_SPRITE_EFFECT_G00644_H
#define TOWN_MAP_DIRECTIONAL_SPRITE_EFFECT_G00644_H
#include "engine/node/allocation.h"
#include "town/map/object_setup.h"
#include "town/scene/list_setup.h"
#include "engine/node.h"
#include "town/map/motion_defaults_data.h"

struct SpriteFrameState;
/* Directional sprite effect. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800F15E4. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_links.h"
#include "sdk/libgte.h"

/* copy_dst in create_directional_sprite_effect */

struct Dst;

struct Elem;








struct TownObjectRecord;
extern void D_800BC6CC(void *, ObjectPosition *, SpriteFrameState *);
#include "shared/sprite_source.h"
extern SpriteSourceEntry town_directional_sprite_entries[];

extern void D_800BC764(struct TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern s32 directional_sprite_loop_interaction_script_pointer;


#endif
