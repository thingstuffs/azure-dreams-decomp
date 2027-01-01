#include "shared/sprite_part_command.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/effect/screen.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_SPELL_LAGRAVE_H
#define DUNGEON_SPELL_LAGRAVE_H
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/ot_link.h"
#include "shared/gpu_packets.h"
#include "shared/scratchpad.h"
#include "shared/entity_height_offsets.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/mesh.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "sdk/libgpu_packets.h"
extern SpritePartCommand shrinking_arc_sprite_source[1];
static __inline__ s32 radial_coordinate(s32 center, s32 trig, s16 radius);
void update_shrinking_arc_effect(RandomAngleSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
ObjectNodeHeader *create_shrinking_arc_effect(ApproachingImpactSpellBody *owner, ObjectPosition *source_position);
void queue_radial_line_burst(FivePointOrbitBody *effect_data, ObjectPosition *origin, s16 step_index, s16 duration);
void build_and_enqueue_five_translucent_quads_between_interpolated_points(FivePointOrbitBody *shape,
                                                                          ObjectPosition *position, s16 scale_num,
                                                                          s16 scale_den);
void queue_perimeter_vertical_quads(FivePointOrbitBody *effect, ObjectPosition *origin, s16 step_in, s16 duration_in);

void draw_screen_overlay_fade(ScreenOverlayFadeBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_screen_overlay_effect(FivePointOrbitBody *orbit);
void update_five_point_orbit_effect(FivePointOrbitBody *effect, ObjectPosition *position);
void update_lagrave_spell(ApproachingImpactSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite);
#endif
