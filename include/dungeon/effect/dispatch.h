/* Complete resident-engine cohort contract. Review pending. */
#ifndef DUNGEON_ENGINE_EFFECT_DISPATCH_H
#define DUNGEON_ENGINE_EFFECT_DISPATCH_H
#include "shared/sprite_part_command.h"
#include "common.h"
#include "dungeon/level/direction_offsets.h"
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
#include "engine/graphics/sprite_scratch.h"

/* Scratchpad layout transform_mesh_and_append_draw_packets works in. */
typedef struct MeshTransformScratch {
    u8 pad_00[0x20];
    u32 *ordering_table; /* the current draw context's depth buckets */
    u8 pad_24[0x4];
    SVECTOR origin;
    VECTOR scale;
    u8 pad_40[0x10];
    MATRIX local_matrix; /* RotMatrix and ScaleMatrix output; its translation takes the mesh position */
    PackedQuadVertex vertices[3];
    u8 pad_88[0x38];
    s32 unk_C0;
    s32 unk_C4;
    s32 unk_C8;
    s32 unk_CC;
    MATRIX composed_matrix; /* CompMatrix of the caller's matrix and local_matrix; loaded with SetRotMatrix/SetTransMatrix */
    s32 origin_screen;
    u8 pad_F4[0x20];
    s32 unk_114;
} MeshTransformScratch;

/* Room-collapse work in the static node floor_collapse_node: create_record_with_effect_callback clears its 0x10 words and
 * installs dispatch_action_callback_by_opcode as the update callback, which reads every field below as a halfword. */
typedef struct FloorCollapseWork {
    s16 phase; /* 0: count down and show the three warnings, then pick the room; 1: lower it; 2: leave the floor */
    s16 unk_02; /* set to 0x20 when the room is chosen; not read here */
    s16 lower_passes; /* lowering passes so far; phase 1 lowers each column by up to this many steps */
    s16 room_index; /* dungeon_rooms index of the collapsing room, or -1 for the whole floor */
    s16 x0; /* first tile column of the collapsing rectangle (room x - 1) */
    s16 y0; /* first tile row (room y - 1) */
    s16 x1; /* tile column past the rectangle (room x + w + 1) */
    s16 y1; /* tile row past the rectangle (room y + h + 1) */
    u16 lower_delay; /* frames until the next lowering pass */
    s16 player_in_room; /* set when the player stood in the room and was teleported; phase 1 then leaves the floor */
    s16 message_step; /* warning message shown last (1..3) */
    s16 message_delay; /* frames until the next warning message */
} FloorCollapseWork;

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
    /* PAD: Bytes 0x00-0x0B, 0x0E-0x0F keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0xC];
    s16 effect_index;
    u8 pad_0E[0x2];
    s16 remaining_ticks;
} VerticalParticleBurstBody;

/* The randomized burst creator installs damp_effect_motion_and_fade on each particle. */
typedef struct DampedParticleBurstBody {
    /* PAD: Bytes 0x00-0x0B, 0x0E-0x0F, 0x12-0x1B keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0xC];
    s16 effect_index;
    u8 pad_0E[0x2];
    s16 remaining_ticks;
    u8 pad_12[0xA];
    s16 skip_action_release;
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
extern SpritePartCommand central_effect_image[];
#endif
