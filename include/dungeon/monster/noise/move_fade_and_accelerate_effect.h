#ifndef DUNGEON_OVL_7F43F800_P02_H
#define DUNGEON_OVL_7F43F800_P02_H
#include "engine/node/registration.h"
#include "common.h"
#include "sdk/libc.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#ifndef NULL
#define NULL 0
void update_noise_behavior(ActorRecord *motion, ObjectPosition *render_ctx, SpriteFrameState *map_entity, ActorRecord *actor);
/* Draw callback copy of queue_projected_mesh_points_and_texture_packets. */
s32 func_80170D2C(u8 *node_data, u16 *position);
#endif
#include "shared/object_flags.h"

/* Body of the drifting particle spawn_random_velocity_offset_effect creates and move_fade_and_accelerate_effect
 * updates: the creator installs the handler on the node whose body it fills. */
typedef struct T_80170F0C_S_func_80D1170C_1 {
    u8 red;   /* 0x00 base colour; the creator stores the packed effect parameter over these bytes */
    u8 green;
    u8 blue;
    u8 pad_03[1];
    union {
        s32 unk_04;
        struct {
            s8 unk_04;
            s8 unk_05;
            s8 unk_06;
            u8 pad_07[1];
        } bytes;
    } unk_04;   /* 0x04 faded colour */
    s32 output_color;   /* 0x08 */
    u8 pad_0C[0x8];
    s16 effect_id;   /* 0x14 */
    u8 pad_16[0x1C];
    s16 remaining;   /* 0x32 */
    s16 duration;   /* 0x34 */
    u8 pad_36[0xA];
    s32 velocity_x;   /* 0x40 */
    s32 velocity_y;   /* 0x44 */
    s32 velocity_z;   /* 0x48 */
    u8 pad_4C[8];
    s32 acceleration_z;   /* 0x54 */
} T_80170F0C_S_func_80D1170C_1;

#include "shared/entity.h"



typedef struct T_80171020_S_80171020_0 {
    u8 pad_00[0x8];
    void * unk_08;
    u8 pad_0C[0x4];
    s32 * unk_10;
    u8 pad_14[0xC];
    s32 unk_20;
} T_80171020_S_80171020_0;   /* temp_v0 in func_80171020 */




#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "shared/object_links.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/position_views.h"
struct ObjectNodeHeader;

   /* obj in func_80171190 */

   /* part_a in func_80171190 */


extern s32 generate_random_value(void);
extern u8 D_80171358[];
#include "dungeon/monster/noise_frames.h"

void move_fade_and_accelerate_effect(T_80170F0C_S_func_80D1170C_1 *effect, IntVector3 *position);
void spawn_random_velocity_offset_effect(ObjectNodeHeader *parent, s16 effect_id, s32 effect_param, s32 unused, s16 x_offset,
    s16 y_offset, s16 z_offset);
void * spawn_noise(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"
/* Draw callback copy of queue_projected_mesh_points_and_texture_packets. */
s32 func_80170D2C(u8 *node_data, u16 *position);
#endif
