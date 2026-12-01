#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_OVL_1930844_H
#define DUNGEON_OVL_1930844_H
#include "common.h"
#include "m2c_compat.h"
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
#define M2C_FIELD(expr, type_ptr, offset) (*(type_ptr)((s8 *)(expr) + (offset)))
#define ovl_1930844_81910EC0_GFX_ROOT_SLOT (&g_game_work)
typedef struct ovl_1930844_819112CC_S_819112CC_3 {
    u8 pad_00[0x18];
    Fixed1616 unk_18;
    u8 pad_1C[0x10];
    Fixed1616 unk_2C;
} ovl_1930844_819112CC_S_819112CC_3;
typedef struct {} ovl_1930844_819112CC_EmptyArg;
#define ovl_1930844_819112CC_GFX_ROOT_SLOT (&g_game_work)
typedef struct ovl_1930844_81911A8C_S_81911A8C_3 {
    u8 pad_00[0x4];
    u8 unk_04;
    s8 unk_05;
    s8 unk_06;
    u8 unk_07;
    s16 unk_08;
    s16 unk_0A;
    s16 unk_0C;
    s16 unk_0E;
} ovl_1930844_81911A8C_S_81911A8C_3;
typedef struct ovl_1930844_81912154_S_80025954_9 {
    u8 pad_00[0x13];
    u8 unk_13;
    u8 pad_14[0x10];
    u8 unk_24;
    u8 unk_25;
} ovl_1930844_81912154_S_80025954_9;
typedef struct ovl_1930844_81912154_LocalStack {
    ObjectPosition destination;
    GteOffset offset;
} ovl_1930844_81912154_LocalStack;
extern u8 shrinking_arc_sprite_source[9];
void apply_attack_power_and_element_effects();
static __inline__ s32 radial_coordinate(s32 center, s32 trig, s16 radius);
void advance_shrinking_arc_effect(RandomAngleSpriteEffectBody *state, ObjectPosition *motion, SpriteFrameState *visual);
void * create_shrinking_arc_effect(ApproachingImpactSpellBody *owner, ObjectPosition *source_position);
void queue_radial_line_burst(FivePointOrbitBody *effect_data, ObjectPosition *origin, s16 step_index, s16 scale_factor);
void build_and_enqueue_five_translucent_quads_between_interpolated_points(FivePointOrbitBody *shape, ObjectPosition *position, s16 scale_num, s16 scale_den);
void queue_perimeter_vertical_quads(FivePointOrbitBody *effect_in, ObjectPosition *origin, s16 step_in, s16 duration_in);

void draw_screen_overlay_fade(ScreenOverlayFadeBody *effect, void *unused, SpriteFrameState *fade_state);
void create_screen_overlay_effect(FivePointOrbitBody *orbit);
void update_five_point_orbit_effect(FivePointOrbitBody *effect, ObjectPosition *position);
void update_approaching_impact_effect(ApproachingImpactSpellBody *state, ObjectPosition *motion, SpriteFrameState *appearance);
#endif
