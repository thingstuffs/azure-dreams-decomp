#ifndef SHARED_DUNGEON_DELAY_VIEWS_H
#define SHARED_DUNGEON_DELAY_VIEWS_H
#include "common.h"
#include "m2c_compat.h"
/* One shared game-view inventory for the delayed-effect producers and callbacks. */
/* Parent work for the delayed targeted effect at node +0x20. Child callbacks
 * set the activity word while the parent waits for its last particles to fade. */
typedef struct DelayedTargetEffect {
    struct ActorRecord *owner;
    struct { u16 flags; } *animation;
    u8 pad_08;
    u8 variant;
    union { s16 s; u16 u; } state;
    u8 pad_0C[0x44];
    union { s16 s; u16 u; } timer;
    union { s16 s; u16 u; } child_activity;
} DelayedTargetEffect;

/* Position/motion prefix of delayed particle nodes, reserved by allocate_list_node.
 * advance_delayed_fading_sprite adds the horizontal motion increments after registration. */
typedef struct {
    s32 f0; /* world X in 16.16 units */
    s32 f4; /* world Y in 16.16 units */
    s32 f8; /* world height in 16.16 units */
    s32 fC; /* X increment per motion update, in 16.16 world units */
    s32 f10; /* Y increment per motion update, in 16.16 world units */
} DelayPosition;

/* Delayed-effect work at node +0x20, reserved by allocate_list_node.
 * brighten_accelerate_and_fade_effect advances its brightness, rising and fade phases. */
typedef struct DelayParticle {
    void * owner; /* owner work pointer; its +0x52 child-activity bit is set during updates */
    u8 pad_04[0x44];
    u16 timer; /* phase countdown in update ticks; reset to 16 before the rising phase */
    s16 fade_step; /* per-update colour decrement */
    s16 phase; /* phase of the installed particle update */
} DelayParticle;   /* r_arg0 in func_800247D8 */

/* Owner-work flag slice referenced by delayed particles; no separate allocation.
 * Delayed particle callbacks mark the owner while they are active. */
typedef struct DelayOwner {
    u8 pad_00[0x52];
    u16 child_activity; /* child-activity flags; each delayed child update sets bit 0x8000 */
} DelayOwner;   /* temp_v1 in func_800247D8 */

typedef struct DelayMotionZ {
    u8 pad_00[0x8];
    s32 z;
} DelayMotionZ;   /* child in func_800247D8 */

/* Sprite part initialized for children emitted by brighten_accelerate_and_fade_effect.
 * allocate_list_node reserves it; the delayed callback animates and fades it. */
typedef struct DelaySprite {
    u8 * frame_entry; /* selected sprite-source entry */
    s8 frame_index; /* source entry index; initialized to zero */
    s8 frame_ticks; /* animation delay/rate byte; initialized to zero */
    u8 pad_06[0x2];
    s32 source; /* command/attachment source copied from source entry +4 */
    s32 color; /* packed little-endian RGB modulation and primitive command byte */
    s16 tpage_abr; /* texture-page blend override; child initialization selects 0x20 */
    u8 pad_12[0x2];
    u16 flags; /* sprite status/render flags */
    u8 pad_16[0x6];
    s16 scale_x; /* horizontal scale; 0x1000 = 1.0 */
    s16 scale_y; /* vertical scale; 0x1000 = 1.0 */
} DelaySprite;   /* temp_s0 in func_800247D8 */



#endif
