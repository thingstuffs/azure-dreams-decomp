#ifndef DUNGEON_MONSTER_KEWNE_KEWNE_ELLIPSE_RING_H
#define DUNGEON_MONSTER_KEWNE_KEWNE_ELLIPSE_RING_H
#include "shared/sprite_part_command.h"

#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/slus_callbacks.h"
#include "common.h"
#include "dungeon/monster/kewne.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/level.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "engine/node/registration.h"
#include "engine/node/allocation.h"
void emit_concentric_ellipse_quads(u16 radius_a_x, u16 radius_a_y, u16 radius_b_x, u16 radius_b_y,
                                   u16 center_x, s16 center_y, s32 *color_b_ptr, s32 *color_a_ptr,
                                   u32 *draw_bucket, s32 start_segment, s32 end_segment);
extern SpritePartCommand kewne_ellipse_ring_sprite_source[1];
extern SpritePartCommand kewne_motion_particle_sprite_source[1];
static __inline__ s16 project_ring_coordinate(s32 radius, s32 trig, u16 center);
#endif
