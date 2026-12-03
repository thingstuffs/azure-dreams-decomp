#ifndef DUNGEON_OVL_7E6E1800_H
#define DUNGEON_OVL_7E6E1800_H
#include "common.h"
#include "dungeon/effect/sprite/shaded_effect_update_flag.h"
#include "sdk/libgte_matrix.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "m2c_compat.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "records/Rec_func_800247B8_arg0.h"
#include "shared/slus_callbacks.h"
#include "shared/entity_height_offsets.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "engine/node.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
struct ObjectNodeHeader;

typedef struct Row_81922998_S_80024198_1 {
    u8 pad_00[0x2];
    s16 unk_02;
    u8 pad_04[0x2];
    s16 unk_06;
    u8 pad_08[0x2];
    s16 unk_0A;
} Row_81922998_S_80024198_1;   /* arg1 in func_80024198 */

typedef struct Row_81922998_S_80024198_2 {
    u8 pad_00[0xF];
    u8 unk_0F;
    u8 pad_10[0x4];
    u16 unk_14;
    u16 unk_16;
    u16 unk_18;
    u16 unk_1A;
} Row_81922998_S_80024198_2;   /* arg2 in func_80024198 */

typedef struct Row_81922998_S_80024198_6 {
    u32 unk_00;
    u32 unk_04;
    u32 unk_08;
    u32 unk_0C;
    u8 pad_10[0x10];
    u16 unk_20;
    u16 unk_22;
    u16 unk_24;
    u16 unk_26;
    u16 unk_28;
    u16 unk_2A;
    u16 unk_2C;
    u16 unk_2E;
    u16 unk_30;
    u16 unk_32;
    u16 unk_34;
    u16 unk_36;
} Row_81922998_S_80024198_6;   /* arg0 in func_80024198 */

/* Projects a shaded quad and adds it to the ordering table when visible. */
typedef struct Row_81922E70_GapNode { u8 pad[8]; void *position; void *appearance; } Row_81922E70_GapNode;

/* Apply the renderer to each node in the linked object chain. */
typedef struct {
    u8 r;
    u8 g;
    u8 b;
    u8 pad;
} Row_81922EC4_DungeonColor;

typedef struct {
    Row_81922EC4_DungeonColor color[8];
    u8 pad_20[0x3A];
    s16 remaining;
    s16 duration;
} Row_81922EC4_DungeonColorWork;

/* Fades four dungeon colors toward black and flags completion when time runs out. */
#ifndef NULL
#define NULL 0
#endif

typedef struct Row_81922FB8_S_800247B8_0 {
    u8 pad_00[0x4];
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
    union {
        struct { s32 v; } at00;
        struct { u8 v; } at00u;
        struct { u8 pad[0x1]; u8 v; } at01;
        struct { u8 pad[0x2]; u8 v; } at02;
    } unk_18;   /* overlapping accesses */
    s32 unk_1C;
    u16 unk_20;
    u16 unk_22;
    u16 unk_24;
    s16 unk_26;
    s16 unk_28;
    s16 unk_2A;
    s16 unk_2C;
    s16 unk_2E;
    s16 unk_30;
    s16 unk_32;
    s16 unk_34;
    s16 unk_36;
    u8 pad_38[0x22];
    s16 unk_5A;
    s16 unk_5C;
} Row_81922FB8_S_800247B8_0;   /* work in func_800247B8 */

typedef struct Row_81922FB8_S_800247B8_1 {
    u8 pad_00[0x8];
    void * unk_08;
    void * unk_0C;
    s32 * unk_10;
    u8 pad_14[0xC];
    s32 unk_20;
} Row_81922FB8_S_800247B8_1;   /* obj in func_800247B8 */

/* Creates an effect at the supplied position with randomized color and radial offsets. */
typedef struct Row_819231FC_S_800249FC_0 {
    u8 pad_00[0x14];
    u16 unk_14;
    u8 pad_16[0x4];
    u16 unk_1A;
    u16 unk_1C;
    u16 unk_1E;
} Row_819231FC_S_800249FC_0;   /* arg2 in func_800249FC */

typedef struct Row_819231FC_S_800249FC_1_pre {
    u16 unk_00;
} Row_819231FC_S_800249FC_1_pre;   /* the 0x2 bytes before arg0 in func_800249FC, addressed as arg0[-1] */

typedef struct Row_819231FC_S_800249FC_1 {
    u8 pad_00[0x5A];
    s16 unk_5A;
} Row_819231FC_S_800249FC_1;   /* arg0 in func_800249FC */

/* Update effect values and flags, then mark the object when its countdown expires. */
typedef struct {
    u8 bytes[12];
} Row_819232EC_U12;

/* cfail-repair: tf7-phase1-cache-v3 */

typedef struct Row_819232EC_S_80024AEC_0 {
    u8 pad_00[0x5A];
    s16 unk_5A;
    s16 unk_5C;
    u8 pad_5E[0x2A];
    s32 unk_88;
} Row_819232EC_S_80024AEC_0;   /* temp_v1 in func_80024AEC */

typedef struct Row_819232EC_S_80024AEC_1 {
    u8 pad_00[0x88];
    s32 unk_88;
} Row_819232EC_S_80024AEC_1;   /* arg0 in func_80024AEC */


/* Create an effect at the supplied position and initialize its rendering state. */

/* Advance the effect, fade it as its timer runs down, and flag it for removal when finished. */
typedef struct Row_81923534_S_80024D34_0 {
    u8 pad_00[0x5A];
    s16 unk_5A;
    s16 unk_5C;
} Row_81923534_S_80024D34_0;   /* sub in func_80024D34 */

/* Creates and initializes an effect at a random offset from the given position. */

/* Phase, caster animation flag, and directional child for the resolved item effect. */
typedef struct ResolvedItemEffect {
    struct ActorRecord *owner;
    u16 *animation_flags;
    u8 pad_08;
    u8 kind;
    s16 phase;
    u8 pad_0C[0x72];
    s16 direction;
    u8 pad_80[4];
    u16 frame;
    s16 complete;
    s16 value;
    u8 pad_8A[0x16];
    s8 tile_x;
    s8 tile_y;
    u8 pad_A2[6];
    ObjectNodeHeader *spawned;
    struct ObjectPosition *motion;
} ResolvedItemEffect;

/* Directional sprite copy allocated by process_resolved_item_value and advanced by its update slot. */
typedef struct ResolvedItemProjectile {
    u8 pad_00[0x56];
    u16 burst_scale;
    s16 phase;
    s16 phase_timer;
    s16 range;
    u8 pad_5E[2];
    s16 has_target;
    s16 impact_delay;
    u8 pad_64[6];
    u8 kind;
    u8 pad_6B;
    u16 direction;
    u8 pad_6E[4];
    u16 color_cycle;
    u8 pad_74[0x10];
    struct ActorRecord *owner;
    struct ActorRecord *target;
    ResolvedItemEffect *controller;
    s16 target_x;
    s16 target_y;
    s16 origin_x;
    s16 origin_y;
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
} ResolvedItemProjectile;

/* Update the effect's color cycle, movement, bursts, and destruction. */
#include "dungeon/system/project_and_queue_visible_shaded_quad.h"
void select_record_entry_and_value(void *state, void *entries, short index);
void select_sprite_entry(void *object, s16 table_index, s16 entry_index);
void func_80047784(SpriteFrameState *object, s16 table_index, s16 entry_index);

extern s32 D_80024670[];
extern s32 D_800246C4[];

extern M2C_UNK D_800249FC;
extern M2C_UNK positioned_effect_sprite_commands_template;

extern u8 D_80024C0C[16];
#include "dungeon/data.h"
#include "shared/entity.h"
void project_and_queue_shaded_quad(Row_81922998_S_80024198_6 *quad, void *position, void *render_state, s16 depth_bias);
s32 draw_linked_shaded_quads(void *state, void *position, void *appearance);
void fade_four_colors_to_black(Row_81922EC4_DungeonColorWork *work);
void create_randomized_radial_effect(ResolvedItemProjectile *source, ObjectPosition *origin, void *unused_sprite);
void update_effect_values_and_expire(Row_819231FC_S_800249FC_1 *object, s32 unused, Row_819231FC_S_800249FC_0 *effect);
void create_positioned_render_effect(Row_819232EC_S_80024AEC_1 *source, ObjectPosition *position, void *unused_sprite);
void grow_sprite_to_double_scale_and_fade(void *entity_data, s32 unused, SpriteFrameState *effect_data);
void create_random_offset_effect(void *unused, ObjectPosition *origin, void *unused_sprite);
void update_effect_cycle_and_bursts(ResolvedItemProjectile *effect, ObjectPosition *motion, SpriteFrameState *sprite);
#endif
