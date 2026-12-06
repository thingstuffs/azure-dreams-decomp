#ifndef DUNGEON_OVL_18D0850_H
#define DUNGEON_OVL_18D0850_H
#include "dungeon/level/tile_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "dungeon/effect.h"
struct ovl_18d0850_818B1664_State;

typedef struct OwnerCounterSpriteBody {
    struct ovl_18d0850_818B1664_State *owner;
} OwnerCounterSpriteBody;

typedef struct RadialHeightSpriteBody {
    struct ovl_18d0850_818B1664_State *owner;
    s16 height_offset;
    s16 height_step;
    u16 origin_x, origin_y, origin_z;
} RadialHeightSpriteBody;

typedef struct RadialHeightSpriteNode {
    ObjectNodeHeader header;
    RadialHeightSpriteBody body;
} RadialHeightSpriteNode;

typedef struct ovl_18d0850_818B11B4_S_818B11B4_0 {
    u8 pad_00[0x10];
    s16 unk_10;
    u8 pad_12[0x4];
    u16 unk_16;
} ovl_18d0850_818B11B4_S_818B11B4_0;
typedef struct ovl_18d0850_818B11B4_S_818B11B4_1 {
    u8 pad_00[0x1A];
    u16 unk_1A;
} ovl_18d0850_818B11B4_S_818B11B4_1;
typedef struct ovl_18d0850_818B1334_S_818B1334_0 {
    s32 unk_00;
    u8 pad_04[0x40];
    s32 unk_44;
} ovl_18d0850_818B1334_S_818B1334_0;
typedef struct ovl_18d0850_818B1334_S_818B1334_1 {
    u8 pad_00[0x10];
    s16 unk_10;
} ovl_18d0850_818B1334_S_818B1334_1;
typedef struct ovl_18d0850_818B1334_S_818B1334_2 {
    u8 pad_00[0x1A];
    u16 unk_1A;
} ovl_18d0850_818B1334_S_818B1334_2;
typedef struct ovl_18d0850_818B1484_S_818B1484_0 {
    s32 unk_00;
    u8 pad_04[0x40];
    s32 unk_44;
} ovl_18d0850_818B1484_S_818B1484_0;
typedef struct ovl_18d0850_818B1484_S_818B1484_1 {
    u8 pad_00[0x10];
    s16 unk_10;
    u8 pad_12[0x4];
    u16 unk_16;
} ovl_18d0850_818B1484_S_818B1484_1;
typedef struct ovl_18d0850_818B1484_S_818B1484_2 {
    u8 pad_00[0x1A];
    u16 unk_1A;
} ovl_18d0850_818B1484_S_818B1484_2;
#define M2C_FIELD(expr, type_ptr, offset)      (*(type_ptr)((s8 *)(expr) + (offset)))
typedef struct {
    u8 pad00[0xA];
    s16 state;
} ovl_18d0850_818B15F4_Func818B15F4Arg;
struct S_818B11B4_0;
struct S_818B11B4_2;
struct S_818B1334_1;
struct S_818B1334_3;
struct S_818B1484_1;
struct S_818B1484_3;
typedef struct ovl_18d0850_818B1664_Motion {
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
    Fixed1616 dx;
    Fixed1616 dy;
    Fixed1616 dz;
} ovl_18d0850_818B1664_Motion;
typedef struct ovl_18d0850_818B1664_WorkFrame {
    ovl_18d0850_818B1664_Motion target;
    s16 distance[3];
} ovl_18d0850_818B1664_WorkFrame;
typedef struct ovl_18d0850_818B1664_TargetInfo {
    u8 pad0[8];
    void *map;
    u8 padC[8];
    u16 flags;
    u8 pad16[14];
    u8 tileX;
    u8 tileY;
} ovl_18d0850_818B1664_TargetInfo;
typedef struct ovl_18d0850_818B1664_EntityHeader {
    u8 pad0[8];
    ovl_18d0850_818B1664_Motion *position;
    ovl_18d0850_818B1664_TargetInfo *info;
} ovl_18d0850_818B1664_EntityHeader;
typedef struct ovl_18d0850_818B1664_Entity {
    u8 pad0[0x2A];
    u16 flags2A;
    u8 pad2C[0x34];
    ActorRecord *child;
    u8 pad64[0x24];
    s16 height;
} ovl_18d0850_818B1664_Entity;
typedef struct ovl_18d0850_818B1664_Resource {
    u16 flags;
} ovl_18d0850_818B1664_Resource;
typedef struct ovl_18d0850_818B1664_State {
    ovl_18d0850_818B1664_Entity *entity;
    ovl_18d0850_818B1664_Resource *resource;
    u8 pad8;
    u8 id;
    s16 state;
    u16 flags;
    s16 direction;
    s16 timer;
    s16 duration;
    s16 child_updates;
    s16 timer2;
    s16 angleStep;
    s16 angles[8];
    s16 pad2A;
    ObjectNodeHeader *effects[10];
} ovl_18d0850_818B1664_State;
typedef struct ovl_18d0850_818B1664_DrawInfo {
    u8 pad0[0xC];
    s32 color;
} ovl_18d0850_818B1664_DrawInfo;
#include "dungeon/effect/screen.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"
extern s32 D_800814A0;
#include "engine/node/registration.h"
#include "dungeon/effect/sprite/shared_entries.h"
extern unsigned char resident_globals_page[];
#include "sdk/libgte.h"
#include "shared/scratchpad.h"
extern M2C_UNK shaded_line_color_scale_table;
extern s32 resolve_record_orientation_or_fallback(void *, void *, s16 *, s32);
void apply_random_actor_value_gain(ActorRecord *entity, s32 value_id, void *record);
void write_fixed_palette_pixels(void *unused0, void *unused1, void *unused2);
void advance_owner_effect_counter(OwnerCounterSpriteBody *effect, ObjectPosition *unused, SpriteFrameState *state);
ObjectNodeHeader *create_owner_counter_sprite_effect(ovl_18d0850_818B1664_State *owner, ovl_18d0850_818B1664_Motion *source);
void advance_height_offset_and_placement(RadialHeightSpriteBody *state, ObjectPosition *position, SpriteFrameState *object);
ObjectNodeHeader *create_radial_height_offset_effect(ovl_18d0850_818B1664_State *owner, ovl_18d0850_818B1664_Motion *origin, s16 motion, s16 frame);
s32 queue_shaded_line_segments(void *unused_0, ObjectPosition *origin, SpriteFrameState *unused_2, s32 point_scale, s32 plane_z, s32 *points_addr, u8 intensity, s32 color_phase);
s32 queue_height_offset_rings(ovl_18d0850_818B11B4_S_818B11B4_0 *source, ObjectPosition *height_ref, SpriteFrameState *context);
s32 queue_phase_shifted_rings(ovl_18d0850_818B1334_S_818B1334_1 *source, ObjectPosition *target, SpriteFrameState *context);
s32 draw_remaining_shaded_rings(ovl_18d0850_818B1484_S_818B1484_1 *effect, ObjectPosition *target, SpriteFrameState *context);
s32 dispatch_effect_state_handler(void *state_ptr, ObjectPosition *second_ptr, SpriteFrameState *third_ptr);
void update_radial_effect_toward_target(ovl_18d0850_818B1664_State *state_arg, ovl_18d0850_818B1664_Motion *motion_arg, ovl_18d0850_818B1664_DrawInfo *draw_info);
#endif
