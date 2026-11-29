#ifndef MODULE_DUNGEON_OVL_CCB000_H
#define MODULE_DUNGEON_OVL_CCB000_H
#include "shared/dungeon_effect_status.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
struct ObjectPosition;
struct ObjectPosition;
#include "dungeon/system.h"
#include "engine/texture.h"
#include "shared/sprite_frame_state.h"
struct EntityLinkNode;

struct ObjectPosition;
struct SpriteFrameState;
#include "common.h"
#include "dungeon/modules.h"
#include "dungeon/actor.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/tile_object.h"
#include "m2c_compat.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "records/Rec_D_80082E80.h"
#include "shared/def_table.h"
#include "records/Rec_func_80173CFC_arg1.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

typedef struct {
    u8 pad0[2];
    u16 x;
    u8 pad4[2];
    u16 y;
    u8 pad8[2];
    u16 z;
} CL_CCB000_8017087C_CopyFields;

typedef struct {
    u8 pad0[0xC];
    u8 r;
    u8 g;
    u8 b;
    u8 padF;
    s16 field10;
    u8 pad12[2];
    u16 field14;
    u8 pad16[6];
    s16 field1C;
    s16 field1E;
} CL_CCB000_8017087C_Part;

typedef struct {
    ObjectNodeHeader header;
    u8 pad20[0x40];
    s32 field60;
} CL_CCB000_8017087C_Object;

typedef struct CL_CCB000_80170920_S_80170920_0 {
    u8 pad_00[0x1C];
    union { s16 s; u16 u; } unk_1C;   /* accessed as both */
    u8 pad_1E[0x6];
    union { u16 s; s16 u; } unk_24;   /* accessed as both */
    s16 unk_26;
} CL_CCB000_80170920_S_80170920_0;   /* arg0 in expand_then_shrink_effect */


/* Expands and brightens the effect, then shrinks and fades it until expiration. */

typedef struct CL_CCB000_80170A5C_S_80170A5C_1 {
    u8 pad_00[0x13];
    s8 unk_13;
    s32 unk_14;
    u8 pad_18[0x4];
    s32 unk_1C;
} CL_CCB000_80170A5C_S_80170A5C_1;   /* result in spawn_block_slot_c */

typedef struct CL_CCB000_80170A5C_S_80170A5C_2 {
    u8 pad_00[0xA];
    s16 unk_0A;
} CL_CCB000_80170A5C_S_80170A5C_2;   /* part0 in spawn_block_slot_c */

typedef struct CL_CCB000_80170A5C_S_80170A5C_4 {
    u8 pad_00[0x8C];
    void * unk_8C;
    u8 pad_90[0xA];
    u8 unk_9A;
    u8 pad_9B[0x1];
    s8 unk_9C;
} CL_CCB000_80170A5C_S_80170A5C_4;   /* result_copy in spawn_block_slot_c */

/* Spawn this overlay's effect object: allocate it, fill its two parts from the attributes and arm its handlers. */

typedef void (*CL_CCB000_80170C24_Callback)(void *, void *, void *, void *);

typedef struct CL_CCB000_80170C24_S_80170C24_0 {
    u8 pad_00[0x4];
    s8 unk_04;
    u8 pad_05[0xF];
    u16 unk_14;
    u8 pad_16[0xE];
    u8 unk_24;
    u8 unk_25;
    u8 pad_26[0x6];
    u8 * unk_2C;
} CL_CCB000_80170C24_S_80170C24_0;   /* monster in func_80158C24 */


/* Runs entity callbacks, updates monster facing, and applies motion and floor collision. */

/* extern */
                     /* extern */
                           /* extern */
                  /* extern */
       /* extern */
                          /* extern */
                      /* extern */
 /* extern */
 /* extern */
 /* extern */
 /* extern */
 /* extern */
 /* extern */
 /* extern */
                            /* extern */
 /* extern */
 /* extern */
 /* extern */
 /* extern */
 /* extern */
 /* extern */

typedef struct CL_CCB000_8017102C_S_8017102C_0 {
    u8 pad_00[0x8C];
    s32 unk_8C;
    u8 pad_90[0x8];
    u16 unk_98;
    u8 unk_9A;
    s8 unk_9B;
} CL_CCB000_8017102C_S_8017102C_0;   /* arg0 in dispatch_block_turn_actions_slot_c */

typedef struct CL_CCB000_8017102C_S_8017102C_1 {
    u8 pad_00[0x1C];
    s32 unk_1C;
    u8 pad_20[0x5];
    u8 unk_25;
    u8 pad_26[0x4];
    s16 unk_2A;
    u8 pad_2C[0x1A];
    u16 unk_46;
    u8 pad_48[0x1C];
    s16 unk_64;
    u8 pad_66[0x7];
    s8 unk_6D;
} CL_CCB000_8017102C_S_8017102C_1;   /* arg3 in dispatch_block_turn_actions_slot_c */

typedef struct CL_CCB000_8017102C_S_8017102C_2 {
    u8 pad_00[0x14];
    u16 unk_14;
    u8 pad_16[0xE];
    union { struct { u8 x; u8 y; } bytes; u16 packed; } tile;
    s8 unk_26;
    u8 pad_27[0x5];
    u8 *unk_2C;
} CL_CCB000_8017102C_S_8017102C_2;   /* arg2 in dispatch_block_turn_actions_slot_c */

typedef struct CL_CCB000_8017102C_S_8017102C_3 {
    u8 pad_00[0x58];
    s32 unk_58;
    u8 pad_5C[0x3E];
    u8 unk_9A;
} CL_CCB000_8017102C_S_8017102C_3;   /* D_800814A8 in dispatch_block_turn_actions_slot_c */

typedef struct CL_CCB000_8017102C_S_8017102C_4 {
    u8 pad_00[0x24];
    u8 unk_24;
    u8 unk_25;
} CL_CCB000_8017102C_S_8017102C_4;   /* &D_80082E80 in dispatch_block_turn_actions_slot_c */

typedef struct CL_CCB000_8017102C_S_8017102C_5 {
    u8 pad_00[0xC];
    u16 unk_0C;
} CL_CCB000_8017102C_S_8017102C_5;   /* ((temp_v0 * 0x14) + &D_800E2970) in dispatch_block_turn_actions_slot_c */

/* Advance the action dispatcher and select the actor's next movement or animation state. */

typedef struct CL_CCB000_80171590_S_80171590_0 {
    u8 pad_00[0x1C];
    u32 unk_1C;
    u8 pad_20[0xA];
    s16 unk_2A;
    u8 pad_2C[0x45];
    union { s8 s; u8 u; } unk_71;   /* accessed as both */
    u8 pad_72[0x18];
    union { s16 s; u16 u; } unk_8A;   /* accessed as both */
} CL_CCB000_80171590_S_80171590_0;   /* state in advance_block_path_slot_c */

typedef struct CL_CCB000_80171590_S_80171590_1 {
    u8 pad_00[0x14];
    u16 unk_14;
    u8 pad_16[0xE];
    u8 unk_24;
    u8 unk_25;
    u8 pad_26[0x6];
    u8 * unk_2C;
} CL_CCB000_80171590_S_80171590_1;   /* arg2 in advance_block_path_slot_c */

typedef struct CL_CCB000_80171590_S_80171590_2 {
    u8 pad_00[0x8C];
    s32 unk_8C;
    u8 pad_90[0x6];
    s16 unk_96;
    u8 pad_98[0x2];
    s8 unk_9A;
    u8 pad_9B[0x9];
    s16 unk_A4;
} CL_CCB000_80171590_S_80171590_2;   /* arg0 in advance_block_path_slot_c */

typedef struct CL_CCB000_80171590_S_80171590_3 {
    u8 pad_00[0x74];
    u8 unk_74;
    u8 pad_75[0x7];
    u8 unk_7C;
} CL_CCB000_80171590_S_80171590_3;   /* (u8 *)state + ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_8A.s in advance_block_path_slot_c */

/* Advances the entity along its stored path and updates movement state. */

/* Selects a movement direction and updates the actor's position and movement state.
 * move_data: the movement record (turn flags at +0x98, turn side at +0x9C); position_data: the grid cell
 * the actor stands on; actor_data: the actor. */

/* extern */

typedef struct CL_CCB000_80171F58_S_80171F58_1 {
    u8 pad_00[0x2C];
    u8 * unk_2C;
} CL_CCB000_80171F58_S_80171F58_1;   /* render_state in begin_block_hop_slot_c */

/* Select the overlay animation for the camera-relative facing and enter action 16. */

typedef struct CL_CCB000_80171FBC_S_80171DA0_1 {
    u8 pad_00[0x24];
    u8 unk_24;
    u8 unk_25;
    u8 pad_26[0x6];
    u8 * unk_2C;
} CL_CCB000_80171FBC_S_80171DA0_1;   /* held_arg2 in try_begin_block_attack_slot_c */

/* Checks whether the actor can transition and starts its directional effect. */

/* extern */
 /* extern */
                          /* extern */
 /* extern */

typedef struct CL_CCB000_80172180_S_80172180_0 {
    u8 pad_00[0x2A];
    s16 unk_2A;
    u8 pad_2C[0x41];
    u8 unk_6D;
    u8 pad_6E[0x3];
    u8 unk_71;
    u8 pad_72[0x12];
    s8 unk_84;
    s8 unk_85;
} CL_CCB000_80172180_S_80172180_0;   /* entity in begin_block_attack_slot_c */

typedef struct CL_CCB000_80172180_S_80172180_1 {
    u8 pad_00[0x8C];
    s32 handler;
    u8 pad_90[0xA];
    s8 action;
    s8 action_tick;
} CL_CCB000_80172180_S_80172180_1;   /* state in begin_block_attack_slot_c */

typedef struct CL_CCB000_80172180_S_80172180_2 {
    u8 pad_00[0x2C];
    u8 * unk_2C;
} CL_CCB000_80172180_S_80172180_2;   /* render_state in begin_block_attack_slot_c */

/* Finish the pending action, restore animation, and advance its entity countdown. */

/* extern */
                      /* extern */
 /* extern */
 /* extern */

typedef struct CL_CCB000_80172298_S_80172628_0 {
    u8 pad_00[0x46];
    u16 unk_46;
    u8 pad_48[0x29];
    u8 unk_71;
    u8 pad_72[0x28];
    s8 unk_9A;
} CL_CCB000_80172298_S_80172628_0;   /* hold_arg0 in check_block_action_ready_slot_c */

/* Update entity state and flags according to the state query result. */

/* extern */
                                /* extern */
            /* extern */
                /* extern */

   /* state in finish_block_tile_move_slot_c */

typedef struct CL_CCB000_80172458_S_80172458_0 {
    u8 pad_00[0x8C];
    void (*unk_8C)(CL_CCB000_8017102C_S_8017102C_0 *, void *, CL_CCB000_8017102C_S_8017102C_2 *, CL_CCB000_8017102C_S_8017102C_1 *);
    s32 unk_90;
    u8 pad_94[0x2];
    u16 unk_96;
    u16 unk_98;
    u8 pad_9A[0x1];
    u8 unk_9B;
    u8 pad_9C[0x2];
    s16 unk_9E;
    s32 unk_A0;
    s16 unk_A4;
    s16 unk_A6;
    u16 unk_A8;
} CL_CCB000_80172458_S_80172458_0;   /* arg0 in update_block_hop_slot_c */

            /* extern */
         /* extern */
                             /* extern */
       /* extern */
              /* extern */
                      /* extern */
                      /* extern */
             /* extern */
                  /* extern */
                      /* extern */
                   /* extern */

/* Updates tile movement and height interpolation, then finalizes the action when its timer expires. */

/* extern */
                /* extern */

typedef struct S_80172944_0 {
    u8 pad_00[0x8C];
    void (*CL_CCB000_80172944_handler)(void *,void *,void *,void *);
} S_80172944_0;   /* state in finish_block_linked_motion_slot_c */

/* Run this action and restore the main state CL_CCB000_80172944_handler after completion. */

typedef struct CL_CCB000_801729A8_S_801729A8_0 {
    u8 pad_00[0x8C];
    void (*unk_8C)(CL_CCB000_8017102C_S_8017102C_0 *, void *, CL_CCB000_8017102C_S_8017102C_2 *, CL_CCB000_8017102C_S_8017102C_1 *);
    u8 pad_90[0x6];
    union { u16 s; s16 u; } timer;   /* accessed as both */
    u8 pad_98[0x3];
    u8 phase;
} CL_CCB000_801729A8_S_801729A8_0;   /* arg0 in update_block_attack_slot_c */

typedef struct CL_CCB000_801729A8_S_801729A8_3 {
    u8 pad_00[0xC];
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
} CL_CCB000_801729A8_S_801729A8_3;   /* arg1 in update_block_attack_slot_c */

/* Advances a timed actor animation and performs its completion cleanup. */

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_1 {
    u8 pad_00[0x8C];
    void *unk_8C;
    u8 pad_90[0x6];
    u16 unk_96;
    u16 unk_98;
    u8 pad_9A[0x1];
    u8 unk_9B;
} CL_CCB000_80172BCC_S_func_80C953CC_1;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_2 {
    u8 pad_00[0xC];
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
} CL_CCB000_80172BCC_S_func_80C953CC_2;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_3 {
    u8 pad_00[0x4];
    s8 unk_04;
    u8 pad_05[0xF];
    u16 unk_14;
    u8 pad_16[0xE];
    u8 unk_24;
    u8 unk_25;
    u8 pad_26[0x6];
    void *unk_2C;
} CL_CCB000_80172BCC_S_func_80C953CC_3;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_4 {
    u8 pad_00[0x8];
    void *unk_08;
    void *unk_0C;
    void *unk_10;
    u8 pad_14[0x8];
    s32 unk_1C;
    u8 pad_20[0xA];
    s16 unk_2A;
    u8 pad_2C[0x1A];
    u16 unk_46;
    u8 pad_48[0x18];
    void *unk_60;
    u8 pad_64[0x9];
    u8 unk_6D;
    u8 pad_6E[0x4];
    union {
        u8 u8;
        s8 s8;
    } unk_72;
    union {
        u8 u8;
        s8 s8;
    } unk_73;
} CL_CCB000_80172BCC_S_func_80C953CC_4;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_5 {
    u8 pad_00[0xA6];
    u16 unk_A6;
} CL_CCB000_80172BCC_S_func_80C953CC_5;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_6 {
    u8 pad_00[0x24];
    s16 unk_24;
    s16 unk_26;
} CL_CCB000_80172BCC_S_func_80C953CC_6;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_7 {
    u8 pad_00[0xA];
    u16 unk_0A;
} CL_CCB000_80172BCC_S_func_80C953CC_7;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_8 {
    u8 pad_00[0x6];
    s16 unk_06;
    void *unk_08;
    u8 unk_0C;
    u8 unk_0D;
    u8 unk_0E;
    u8 pad_0F[0x1];
    s16 unk_10;
    u8 pad_12[0xA];
    s16 unk_1C;
    s16 unk_1E;
} CL_CCB000_80172BCC_S_func_80C953CC_8;

typedef struct CL_CCB000_80172BCC_S_func_80C953CC_9 {
    u8 unk_00;
    u8 pad_01[0x9];
    u16 unk_0A;
    s32 unk_0C;
} CL_CCB000_80172BCC_S_func_80C953CC_9;

typedef struct CL_CCB000_80172BCC_Copy12 {
    u8 bytes[12];
} CL_CCB000_80172BCC_Copy12;

typedef struct CL_CCB000_80172BCC_Item {
    u8 pad[0x12];
    u8 kind;
    u8 pad2;
} CL_CCB000_80172BCC_Item;

/* Advance the actor's item action, spawn its effect, and restore its position when finished. */

typedef struct CL_CCB000_801730E0_S_801730E0_0 {
    u8 pad_00[0x8C];
    u8 * unk_8C;
    u8 pad_90[0x6];
    union { u16 s; s16 u; } timer;   /* accessed as both */
    u8 pad_98[0x3];
    u8 phase;
} CL_CCB000_801730E0_S_801730E0_0;   /* arg0 in update_block_value_reaction_slot_c */

/* Advance the action wait states, then reset motion and switch scripts. */

/* extern */

/* Delegate this action to its resident implementation. */

/* extern */

/* Delegate this action to its resident implementation. */

/* extern */

/* Delegate this action to its resident implementation. */

/* extern */

typedef struct S_80173364_0 {
    u8 pad_00[0x8C];
    void (*CL_CCB000_80173364_handler)(void *,void *,void *,void *);
} S_80173364_0;   /* state in finish_block_hop_grow_slot_c */

/* Run this action and restore the main state CL_CCB000_80173364_handler when it completes. */

typedef struct CL_CCB000_8017339C_S_80173D4C_0 {
    u8 pad_00[0x8C];
    void * unk_8C;
    u8 pad_90[0xB];
    u8 unk_9B;
} CL_CCB000_8017339C_S_80173D4C_0;   /* arg0 in update_block_status_animation_slot_c */

typedef struct CL_CCB000_8017339C_S_80173D4C_1 {
    u8 pad_00[0x14];
    u16 unk_14;
    u8 pad_16[0x10];
    s8 unk_26;
} CL_CCB000_8017339C_S_80173D4C_1;   /* arg2 in update_block_status_animation_slot_c */

typedef struct CL_CCB000_8017339C_S_80173D4C_2 {
    u8 pad_00[0x1C];
    s32 unk_1C;
    u8 pad_20[0x5];
    u8 unk_25;
    u8 pad_26[0x4];
    s16 unk_2A;
    u8 pad_2C[0x38];
    s16 unk_64;
    u8 pad_66[0x7];
    s8 unk_6D;
} CL_CCB000_8017339C_S_80173D4C_2;   /* arg3 in update_block_status_animation_slot_c */

/* Advances the actor_in action state and updates its directional animation. */

typedef struct CL_CCB000_8017372C_S_801740DC_0 {
    u8 pad_00[0x8C];
    void * unk_8C;
    u8 pad_90[0xB];
    u8 unk_9B;
} CL_CCB000_8017372C_S_801740DC_0;   /* arg0 in wait_block_mp_recovery_slot_c */

/* Updates actor state, directional animation, and the shared transition counter. */

/* extern */
                                /* extern */
                  /* extern */

typedef struct S_80173A38_0 {
    u8 pad_00[0x8C];
    void (*CL_CCB000_80173A38_unk_8C)(void *,void *,void *,void *);
} S_80173A38_0;   /* arg0 in update_block_parent_motion_slot_c */

typedef struct CL_CCB000_80173A38_S_80173A38_2 {
    u8 pad_00[0x1C];
    s32 unk_1C;
    u8 pad_20[0xA];
    s16 unk_2A;
} CL_CCB000_80173A38_S_80173A38_2;   /* arg3 in update_block_parent_motion_slot_c */

/* Restore the main action handler after movement, or select its fallback animation. */

/* extern */
                /* extern */


/* Run this action and restore the main state CL_CCB000_80173B00_handler after completion. */

/* extern */

typedef struct S_80173B64_0 {
    u8 pad_00[0x8C];
    void (*CL_CCB000_80173B64_handler)(void *,void *,void *,void *);
} S_80173B64_0;   /* state in finish_block_terrain_move_slot_c */

/* Run this action and restore the main state CL_CCB000_80173B64_handler when it completes. */

/* extern */

typedef struct S_80173B9C_0 {
    u8 pad_00[0x8C];
    void (*CL_CCB000_80173B9C_handler)(void *,void *,void *,void *);
} S_80173B9C_0;   /* state in finish_block_spinning_fall_slot_c */

/* Run this action and restore the main state CL_CCB000_80173B9C_handler when it completes. */

/* extern */

typedef struct S_80173BD4_0 {
    u8 pad_00[0x8C];
    void (*CL_CCB000_80173BD4_handler)(void *,void *,void *,void *);
} S_80173BD4_0;   /* state in finish_block_fade_in_slot_c */

/* Run this action and restore the main state CL_CCB000_80173BD4_handler when it completes. */

/* Fade the primitive color and flag the effect when its countdown expires. */

typedef struct {
    u32 word[3];
} __attribute__((packed)) CL_CCB000_80173CFC_Copy12;


typedef struct CL_CCB000_80173CFC_S_80173CFC_1 {
    u8 pad_00[0x6];
    s16 unk_06;
    void * unk_08;
    s8 unk_0C;
    s8 unk_0D;
    s8 unk_0E;
    u8 pad_0F[0x1];
    s16 unk_10;
    u8 pad_12[0x2];
    u16 unk_14;
    u8 pad_16[0x4];
    s16 unk_1A;
    s16 unk_1C;
    s16 unk_1E;
} CL_CCB000_80173CFC_S_80173CFC_1;   /* data in create_gray_fading_sprite_slot_c */

/* Creates an effect at an offset from the source position with randomized rotation. */

/* Projects a quad and adds it to the ordering table when visible. */



/* extern */

/* Render every point in the linked effect chain. */


/* Update an effect's color phases, burst, movement, and remaining lifetime. */

typedef struct CL_CCB000_80174724_S_80C96F24_0 {
    u8 pad_00[0xA4];
    u16 unk_A4;
} CL_CCB000_80174724_S_80C96F24_0;   /* arg0 in create_segmented_effect_rings_slot_c */

typedef struct CL_CCB000_80174724_S_80C96F24_2 {
    u8 pad_00[0xA4];
    u16 unk_A4;
} CL_CCB000_80174724_S_80C96F24_2;   /* arg0_reload in create_segmented_effect_rings_slot_c */

typedef struct CL_CCB000_80174724_S_80C96F24_4 {
    u8 pad_00[0x8];
    void * unk_08;
    u8 unk_0C;
    u8 unk_0D;
    u8 unk_0E;
    u8 pad_0F[0x1];
    s16 unk_10;
    u8 pad_12[0x2];
    u16 unk_14;
    u8 pad_16[0x6];
    s16 unk_1C;
    s16 unk_1E;
} CL_CCB000_80174724_S_80C96F24_4;   /* state in create_segmented_effect_rings_slot_c */

typedef struct CL_CCB000_80174724_S_80C96F24_6 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} CL_CCB000_80174724_S_80C96F24_6;   /* arg1_reload in create_segmented_effect_rings_slot_c */

typedef struct CL_CCB000_80174724_S_80C96F24_7 {
    u8 pad_00[0xA4];
    u16 unk_A4;
} CL_CCB000_80174724_S_80C96F24_7;   /* arg0_counter in create_segmented_effect_rings_slot_c */

typedef struct {
    u8 bytes[12];
} CL_CCB000_80174724_Copy12;

extern void *memcpy(void *, const void *, u32);

/* Create three bands of eight effect segments around the supplied position. */

/* extern */

typedef struct CL_CCB000_80174B3C_S_80174B3C_0 {
    u8 pad_00[0x6D];
    s8 unk_6D;
    u8 pad_6E[0x3];
    u8 unk_71;
} CL_CCB000_80174B3C_S_80174B3C_0;   /* entity in begin_block_action_23_slot_c */

typedef struct S_80174B3C_1 {
    u8 pad_00[0x8C];
    void (*CL_CCB000_80174B3C_handler)();
    u8 pad_90[0xA];
    s8 action;
    s8 action_tick;
} S_80174B3C_1;   /* state in begin_block_action_23_slot_c */

typedef struct CL_CCB000_80174B3C_S_80174B3C_2 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x6];
    u16 unk_0A;
} CL_CCB000_80174B3C_S_80174B3C_2;   /* &g_dungeon_status in begin_block_action_23_slot_c */

/* Enter action 23, then release the state CL_CCB000_80174B3C_handler when the entity action completes. */

/* Processes input, then blends three state channels toward 0x80 and marks completion. */

typedef struct CL_CCB000_80174D14_S_80C97514_12 {
    u8 pad_00[0x8];
    void * unk_08;
} CL_CCB000_80174D14_S_80C97514_12;   /* temp_v0_2 in update_block_replacement_slot_c */

typedef struct CL_CCB000_80174D14_S_80C97514_15 {
    u8 pad_00[0x2A];
    u16 unk_2A;
} CL_CCB000_80174D14_S_80C97514_15;   /* ((Rec_D_80082E80 *)arg3)->unk_60.as_pv in update_block_replacement_slot_c */

typedef struct CL_CCB000_80174D14_S_80C97514_0_pre {
    u16 unk_00;
} CL_CCB000_80174D14_S_80C97514_0_pre;   /* the 0x2 bytes before arg0 in update_block_replacement_slot_c, addressed as arg0[-1] */

typedef struct CL_CCB000_80174D14_S_80C97514_0 {
    u8 pad_00[0x96];
    u16 timer;
    u8 pad_98[0x3];
    u8 phase;
    u8 pad_9C[0x8];
    s16 unk_A4;
    u8 pad_A6[0x6];
    void * unk_AC;
} CL_CCB000_80174D14_S_80C97514_0;   /* arg0 in update_block_replacement_slot_c */

typedef struct CL_CCB000_80174D14_S_80C97514_2 {
    u8 unk_00;
} CL_CCB000_80174D14_S_80C97514_2;   /* &D_8015D3A9 in update_block_replacement_slot_c */

typedef struct CL_CCB000_80174D14_S_80C97514_4 {
    u8 unk_00;
    u8 unk_01;
    u8 unk_02;
} CL_CCB000_80174D14_S_80C97514_4;   /* temp_a1 in update_block_replacement_slot_c */

typedef struct CL_CCB000_80174D14_S_80C97514_5 {
    ObjectNodeHeader header;
} CL_CCB000_80174D14_S_80C97514_5;   /* temp_v0_2 in update_block_replacement_slot_c */

typedef struct CL_CCB000_80174D14_S_80C97514_7 {
    u8 pad_00[0x4];
    s8 unk_04;
    u8 pad_05[0x7];
    union { s32 s; void * u; } unk_0C;   /* accessed as both */
    s32 unk_10;
    u16 unk_14;
    u8 pad_16[0x6];
    s16 unk_1C;
    s16 unk_1E;
    u8 pad_20[0xC];
    u8 * unk_2C;
} CL_CCB000_80174D14_S_80C97514_7;   /* temp_s0 in update_block_replacement_slot_c */

typedef struct CL_CCB000_80174D14_S_80C97514_9_pre {
    void * unk_00;
    u8 pad_04[0x10];
} CL_CCB000_80174D14_S_80C97514_9_pre;   /* the 0x14 bytes before temp_v1_3 in update_block_replacement_slot_c, addressed as temp_v1_3[-1] */

typedef struct CL_CCB000_80174D14_S_80C97514_9 {
    u8 pad_00[0x2A];
    u16 unk_2A;
} CL_CCB000_80174D14_S_80C97514_9;   /* temp_v1_3 in update_block_replacement_slot_c */

/* cfail-repair: tf7-phase1-cache-v3 */
     /* extern */
s32 Control_CD(); /* extern */
 /* extern */
 /* extern */
                           /* extern */
           /* extern */
              /* extern */
                /* extern */
                          /* extern */
                      /* extern */
             /* extern */
                 /* extern */
                /* extern */
                     /* extern */
     /* extern */
 /* extern */
      /* extern */

/* Advances the actor transition through turning, color blending, effects, and model replacement. */

typedef void (*CL_CCB000_8017523C_ActionCallback)(void *,void *,void *,void *);

/* Resume the action dispatcher after the resident action completes. */

typedef void (*CL_CCB000_80175274_ActionCallback)(void *,void *,void *,void *);

/* Resume the action dispatcher after the resident action completes. */
extern u8 resource_completion_callback_address[];
extern u16 reference_tile_position_alias;
extern DungeonGlobalStatus g_dungeon_status;
extern u16 dungeon_status_flags_alias;
extern u8 dungeon_resource_buffer[];
extern u8 block_slot_c_frame_set_2[];
extern u8 block_slot_c_direction_frames[];
extern u8 block_slot_c_hurt_direction_frames[8];
extern u8 block_slot_c_hop_start_direction_frames[8];
extern u8 block_slot_c_hop_direction_frames[];
extern u8 block_slot_c_landing_direction_frames[];
extern u8 block_slot_c_attack_direction_frames[];
extern M2C_UNK block_slot_c_defeat_direction_frames;
extern u8 block_slot_c_spell_direction_frames[8];
extern u8 block_slot_c_frame_set[8];
extern u8 ccb000_frame_set_1[];
extern u8 ccb000_status_frames[];
extern s32 block_slot_c_image_commands;
extern s16 block_slot_c_linked_effect_initial_state;
extern u8 block_slot_c_replacement_effect_offsets[];
extern u8 block_slot_c_gray_sprite_source[12];
extern u8 block_slot_c_ring_segment_source[12];
extern CL_CCB000_80170C24_Callback block_slot_c_callbacks[];
extern CL_CCB000_80172BCC_Copy12 block_slot_c_spell_sprite_source;
extern u8 block_slot_c_image_load_done;
extern u8 block_slot_c_effect_load_done;
extern s32 block_slot_c_replacement_source_word;
extern void select_record_entry_and_value(void *state_data, void *entry_data, short index);
extern void sound_set_cd_cue_parameters(int value_0, int value_1, int value_2, int value_3);
extern void *allocate_list_node(s32, void *);
extern void run_cd_image_commands(u32 *stream_ref, u8 *state, s32 execute);
extern void initialize_timed_motion_step(s32, s32);
extern s32 get_entity_effect_value(void *, s32);
extern void clear_slots_of_type(void *, s32);
extern void func_80042B68(void *, s32);
extern int read_stream_cue_start_offset(void);
extern s32 register_node(ObjectNodeHeader *, void *);
extern void unlink_node(void *node);
extern void select_sprite_entry(void *, s16, s16);
extern void func_80047784(void *, s16, s16);
extern void advance_sprite_animation_and_textures(void *entity);
extern s32 lookup_masked_byte_table(ActorRecord *actor);
extern void unlink_entity_node(struct EntityLinkNode *node);
extern s16 check_entity_relation(ActorRecord *entry, ActorRecord *anchor);
extern void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
extern void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
extern s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
extern s16 check_movement_clearance_and_height(s16,void *,void *,s32);
extern void prepare_directional_attack(void *, void *, s16, s32, s32);
#include "dungeon/item/find_active_rect_containing_point_api.h"
extern s16 get_tile_chebyshev_distance(void *, void *);
extern s16 test_neighbor_position_relation(s32 src_x, s32 src_y, s32 dst_x, s32 dst_y);
extern s16 get_actor_height_difference(void *,void *);
extern void apply_monster_koyaw_data(s32 flags, s8 *dst);
extern void *find_adjacent_actor(ActorRecord *entity, u16 x, u16 y);
extern s32 probe_directional_neighbor(); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void *scan_actor_along_heading(ActorRecord *source, s32 start_x, s32 start_y, s16 heading, s16 max_steps);
extern s32 get_rounded_facing_and_rounding_flag(s16 start_x, s16 start_y, s16 end_x, s16 end_y, u16 *flags);
extern s32 select_actor_route_target(u8 *actor_held, s32 kind, u8 *work_p, u16 *out);
extern void decrement_monster_entry_count(s16 requested_id, s16 requested_type);
extern void update_actor_proximity_flag(void *source, void *state, s32 lower_limit, s32 upper_limit, s8 *result);
extern s32 can_entity_gain_level(void *);
extern void set_record_integer_tile_center(void *, s32, s32);
extern s16 try_claim_dungeon_action_slot(ActorRecord *actor);
extern s32 has_pending_dungeon_activity(void *);
extern s32 has_pending_actor_or_turn_action(void *);
extern s32 check_entity_interaction_compatibility();
extern void set_or_clear_actor_status_slot(void *, s32, s32);
extern s32 generate_random_value(); /* Unprototyped: zero or one ignored argument; retail overwrites the first argument. */
extern void on_actor_status_updated(void *);
extern void update_actor_status_and_mp(void *);
extern void initialize_actor_sprite_and_animation(void *, void *, void *, s16);
extern s32 refresh_actor_facing_and_lifecycle();
extern void begin_pushed_actor_move(void *state_in, struct ObjectPosition *unused, void *position_in, void *actor_in);
extern s32 begin_ready_actor_directional_action(void *, void *, void *, u8 *);
extern void begin_actor_move_to_target_facing(void *, void *, void *, void *);
extern s32 reset_actor_action_state(void *actor, struct ObjectPosition *unused, SpriteFrameState *sprite, u8 *direction_frames);
extern s32 update_actor_movement_to_tile(ActorRecord *,void *,void *,void *);
extern s32 update_linked_actor_motion(void *state, ObjectPosition *transform, SpriteFrameState *config, ActorRecord *object);
extern s32 update_actor_hop_and_shrink(void *,struct ObjectPosition *,struct SpriteFrameState *,void *);

extern s32 interpolate_actor_to_terrain_tile(void *,void *,void *,void *);
extern s32 update_spinning_actor_fall(void *,void *,SpriteFrameState *,void *);
extern s32 propagate_actor_action_flag(void *,void *,void *,void *);
extern s32 update_actor_transform_from_parent(void *, void *, void *, void *);
extern s32 update_actor_fade_in(ActorRecord *object, ObjectPosition *unused, SpriteFrameState *effect);
extern void spend_actor_mp(void *, s32);

extern void * create_status_linked_render_effect(struct ObjectPosition *source_pos, s32 render_param, s16 initial_state, s8 *status);
extern s16 relink_entity_and_clear_high_flag(void *context, void *position, ActorRecord *entity, s16 near_range, s16 far_range, s8 *state_out_addr);
/* Retail banks use the signed-halfword height-query return view; this
 * is the existing certified fa7000 contract, not a per-function flag. */
extern s16 sample_terrain_surface_height(s32,s32,s16);

void initialize_block_sprite_copy_slot_c(CL_CCB000_8017087C_Object *object, s32 field60_value, CL_CCB000_8017087C_CopyFields *source_coords);
void expand_then_shrink_effect(void *effect_arg, void *unused, SpriteFrameState *visual);
void *spawn_block_slot_c(s16 spawn_flags, s16 attr_a, s16 attr_b, s32 attr_c);
void dispatch_block_turn_actions_slot_c(CL_CCB000_8017102C_S_8017102C_0 *state, void *motion, CL_CCB000_8017102C_S_8017102C_2 *sprite, CL_CCB000_8017102C_S_8017102C_1 *actor);
void advance_block_path_slot_c(void *motion, ObjectPosition *update_param, void *entity, void *state);
void choose_block_move_slot_c(Rec_func_800A9E70_arg0 *move_data, ObjectPosition *context, TileObject *position_data, ActorRecord *actor_data);
s32 try_begin_block_attack_slot_c(Rec_func_800A9E70_arg0 *action_state, ObjectPosition *motion_param, void *sprite_arg, ActorRecord *actor);
void begin_block_attack_slot_c(CL_CCB000_80172180_S_80172180_1 *state, s32 position, CL_CCB000_80172180_S_80172180_2 *render_state, void *entity);
s32 check_block_action_ready_slot_c(void *entity_arg, ObjectPosition *primary_context_arg, void *secondary_context_arg, s32 force_state_arg);
void finish_block_tile_move_slot_c(ActorRecord *state_arg,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_hop_slot_c(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *map_entry, ActorRecord *actor);
void finish_block_linked_motion_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_block_spell_slot_c(ActorRecord *work, ObjectPosition *position, SpriteFrameState *entity, CL_CCB000_80172BCC_S_func_80C953CC_4 *actor);
void update_block_value_reaction_slot_c(CL_CCB000_801730E0_S_801730E0_0 *state, struct ObjectPosition *motion, struct SpriteFrameState *action, ActorRecord *entity);
void update_block_defeat_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_hop_shrink_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_removal_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_hop_grow_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void update_block_status_animation_slot_c(void *action, ObjectPosition *context, SpriteFrameState *sprite_in, ActorRecord *actor_in);
void wait_block_mp_recovery_slot_c(void *actor_in, ObjectPosition *position, SpriteFrameState *target, ActorRecord *entity_in);
void update_block_parent_motion_slot_c(S_80173A38_0 *state, ObjectPosition *position, SpriteFrameState *sprite, CL_CCB000_80173A38_S_80173A38_2 *actor);
void finish_block_thrown_travel_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_block_terrain_move_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_spinning_fall_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void finish_block_fade_in_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity);
void spin_and_fade_gray_sprite_slot_c(GrayFadeSpriteBody *effect, s32 unused, SpriteFrameState *sprite);
void create_gray_fading_sprite_slot_c(void *unused_context, ObjectPosition *source_pos, SpriteFrameState *unused_value, s16 scale);
void draw_shaded_effect_quad_slot_c(RadialBandSegment *quad, ObjectPosition *position, SpriteFrameState *render_info, s16 depth_bias);
s32 draw_linked_effect_quads_slot_c(void *point, ObjectPosition *position, SpriteFrameState *color);
void update_flashing_effect_segment_slot_c(RadialBandSegment *effect, ObjectPosition *position, SpriteFrameState *effect_param);
void create_segmented_effect_rings_slot_c(CL_CCB000_80174724_S_80C96F24_0 *owner, ObjectPosition *origin, SpriteFrameState *entity);
void begin_block_action_23_slot_c(S_80174B3C_1 *state, ObjectPosition *unused_position, void *unused_render_state, ActorRecord *entity);
void func_8015CBE8(u8 *task, void *context, u8 *input);
void update_block_replacement_slot_c(CL_CCB000_80174D14_S_80C97514_0 *state, ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor);
void finish_block_floor_trap_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity);
void finish_block_action_flag_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity);
#endif
