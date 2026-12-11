/* Complete resident-engine cohort contract. Review pending. */
#ifndef DUNGEON_ENGINE_EFFECT_DISPATCH_H
#define DUNGEON_ENGINE_EFFECT_DISPATCH_H
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"

/* Camera slot data of the target tracker: the view slot's callback is called with the address of the
 * slot's second word, and select_nearby_target_and_initialize_slot fills the same bytes. */
typedef struct TargetTrackingBody {
    void *output; /* points at the position words that follow */
    u16 x; /* tracked position, X */
    u16 y; /* tracked position, Y */
    s16 height; /* terrain height under the tracked position, or its Z when the terrain query fails */
    u8 pad_0A[0x2];
    u16 *target_position; /* the tracked object's position words (x, y, z halfwords at +2, +6, +0xA) */
    u8 pad_10[0x4];
    s32 work_14; /* the view slot's progress word; the target selection sets it to 9 */
    s32 work_18; /* the view slot's interpolation step word; the target selection clears it */
    u8 pad_1C[0x8];
    s16 frames_left; /* frames left in the camera's height transition */
    s16 offset_z; /* view offset the transition approaches */
    s32 work_28; /* the view slot's word after the transition pair; the target selection clears it */
    u8 pad_2C[0x8];
    ObjectNodeHeader *tracked_node; /* node followed by the tracker; cleared when it is removed */
} TargetTrackingBody;

/* Lifetime and activity index for the vertical particle burst update. */
typedef struct VerticalParticleBurstBody {
    u8 pad_00[0xC];
    s16 effect_index;
    u8 pad_0E[0x2];
    s16 remaining_ticks;
} VerticalParticleBurstBody;

/* The randomized burst creator installs damp_effect_motion_and_fade on each particle. */
typedef struct DampedParticleBurstBody {
    u8 pad_00[0xC];
    s16 effect_index;
    u8 pad_0E[0x2];
    s16 remaining_ticks;
    u8 pad_12[0xA];
    s16 unk_1C;
} DampedParticleBurstBody;

/* The central effect creator places this state at object +0x20. The item
 * caller stores its floor-position index in the same body at state +0x20. */
typedef struct CentralChildEffectState {
    void *parent;
    u8 pad4[9];
    s8 angle;
    u8 pad14[2];
    s16 mode;
    s16 value;
    u8 pad20[4];
    s16 height;
    s16 frame;
    s16 speed;
    s16 limit;
    s16 item_position_index;
} CentralChildEffectState;

ObjectNodeHeader *create_central_and_child_effects(s16 tile_x, s16 tile_y, s16 z, s16 height, s16 speed);

void advance_effect_motion_and_fade(VerticalParticleBurstBody *effect_data,
                                    ObjectPosition *motion,
                                    SpriteFrameState *primitive);


#include "engine/scene.h"
extern u8 central_effect_image[];
#endif
