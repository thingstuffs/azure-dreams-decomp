/* Complete resident-engine cohort contract; review pending. */
#ifndef DUNGEON_ENGINE_TRANSITION_EFFECTS_H
#define DUNGEON_ENGINE_TRANSITION_EFFECTS_H
#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_D_800287A4.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/record_ptrs.h"
#include "shared/tile_object.h"
#include "modules/dungeon_engine_transition_effects_abi_views.h"
#include "modules/dungeon_engine_transition_effects_fragment_b7c20.h"
void draw_fullscreen_fade(void *effect, ObjectPosition *unused, SpriteFrameState *fade);

#endif
