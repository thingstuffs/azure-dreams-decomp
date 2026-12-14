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

#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* The moving point stores its original color and publishes a faded copy each tick. */
typedef struct NoiseDriftingPointBody {
    SpriteColor base_color;
    SpriteColor current_color;
    s32 output_color;
    u8 pad_0C[8];
    s16 effect_id;
    u8 pad_16[0x1C];
    s16 remaining;
    s16 duration;
    u8 pad_36[0xA];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    u8 pad_4C[8];
    s32 acceleration_z;
} NoiseDriftingPointBody;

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

void move_fade_and_accelerate_effect(NoiseDriftingPointBody *effect, ObjectPosition *position);
void spawn_random_velocity_offset_effect(ObjectNodeHeader *parent, s16 effect_id, s32 effect_param, s32 unused, s16 x_offset,
    s16 y_offset, s16 z_offset);
void * spawn_noise(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"
/* Draw callback copy of queue_projected_mesh_points_and_texture_packets. */
s32 func_80170D2C(u8 *node_data, u16 *position);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* update_noise_behavior at 0x80171760. */
void noise_ability_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif
