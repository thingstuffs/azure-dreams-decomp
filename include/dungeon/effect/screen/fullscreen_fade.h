#ifndef DUNGEON_EFFECT_SCREEN_FULLSCREEN_FADE_H
#define DUNGEON_EFFECT_SCREEN_FULLSCREEN_FADE_H
#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/record_ptrs.h"
#include "shared/tile_object.h"
#include "dungeon/item/effect/spawn_radial_particle_burst.h"
#include "dungeon/effect/screen/tile_height_upload_rect.h"
void draw_fullscreen_fade(void *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);

#endif
