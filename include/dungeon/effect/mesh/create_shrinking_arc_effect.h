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
typedef struct ovl_1930844_81910844_S_81910844_2 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
} ovl_1930844_81910844_S_81910844_2;
typedef struct ovl_1930844_81910844_S_81910844_3 {
    u8 pad_00[0x1A];
    u16 unk_1A;
    u16 unk_1C;
    u16 unk_1E;
} ovl_1930844_81910844_S_81910844_3;
#define M2C_FIELD(expr, type_ptr, offset) (*(type_ptr)((s8 *)(expr) + (offset)))
typedef struct ovl_1930844_81910970_S_80024170_4 {
    u8 pad_00[0x8];
    s32 unk_08;
} ovl_1930844_81910970_S_80024170_4;
#define ovl_1930844_81910EC0_GFX_ROOT_SLOT (&g_game_work)
typedef struct ovl_1930844_819112CC_S_819112CC_0 {
    u8 pad_00[0xA];
    s16 unk_0A;
    u8 pad_0C[0x2];
    s16 unk_0E;
    u16 unk_10;
    s16 unk_12;
    u8 pad_14[0x2C];
    u8 unk_40;
    u8 unk_41;
    u8 unk_42;
} ovl_1930844_819112CC_S_819112CC_0;
typedef struct ovl_1930844_819112CC_S_819112CC_1 {
    s32 unk_00;
    s32 unk_04;
    u8 pad_08[0x2];
    u16 unk_0A;
} ovl_1930844_819112CC_S_819112CC_1;
typedef struct ovl_1930844_819112CC_S_819112CC_3 {
    u8 pad_00[0x18];
    union { struct { s32 v; } at00; struct { u8 pad[0x2]; u16 v; } at02; } unk_18;   
    u8 pad_1C[0x10];
    union { struct { s32 v; } at00; struct { u8 pad[0x2]; u16 v; } at02; } unk_2C;   
} ovl_1930844_819112CC_S_819112CC_3;
typedef struct {} ovl_1930844_819112CC_EmptyArg;
#define ovl_1930844_819112CC_GFX_ROOT_SLOT (&g_game_work)
typedef struct ovl_1930844_81911A8C_S_81911A8C_2 {
    union { void * s; s32 u; } unk_00;   
} ovl_1930844_81911A8C_S_81911A8C_2;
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
typedef struct ovl_1930844_81911A8C_S_81911A8C_4 {
    u8 pad_00[0x5];
    s8 unk_05;
} ovl_1930844_81911A8C_S_81911A8C_4;
typedef struct ovl_1930844_81912154_S_80025954_2 {
    u8 pad_00[0xC];
    s32 unk_0C;
} ovl_1930844_81912154_S_80025954_2;
typedef struct ovl_1930844_81912154_S_80025954_4 {
    u8 pad_00[0x8];
    s32 unk_08;
} ovl_1930844_81912154_S_80025954_4;
typedef struct ovl_1930844_81912154_S_80025954_5 {
    union {
        struct { s32 v; } at00;
        struct { u8 pad[0x2]; u16 v; } at02;
        struct { u8 pad[0x2]; s16 v; } at02u;
    } unk_00;   
    union {
        struct { s32 v; } at00;
        struct { u8 pad[0x2]; u16 v; } at02;
        struct { u8 pad[0x2]; s16 v; } at02u;
    } unk_04;   
    union {
        struct { s32 v; } at00;
        struct { u8 pad[0x2]; u16 v; } at02;
        struct { u8 pad[0x2]; s16 v; } at02u;
    } unk_08;   
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
} ovl_1930844_81912154_S_80025954_5;
typedef struct ovl_1930844_81912154_S_80025954_9 {
    u8 pad_00[0x13];
    u8 unk_13;
    u8 pad_14[0x10];
    u8 unk_24;
    u8 unk_25;
} ovl_1930844_81912154_S_80025954_9;
typedef struct ovl_1930844_81912154_S_80025954_11 {
    u8 pad_00[0x10];
    s32 unk_10;
    s32 unk_14;
} ovl_1930844_81912154_S_80025954_11;
typedef struct ovl_1930844_81912154_S_80025954_14 {
    u8 pad_00[0x14];
    u16 unk_14;
} ovl_1930844_81912154_S_80025954_14;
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
