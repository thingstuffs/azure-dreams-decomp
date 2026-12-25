#ifndef SHARED_DUNGEON_PROJECTILE_VIEWS_H
#define SHARED_DUNGEON_PROJECTILE_VIEWS_H
#include "common.h"
#include "sdk/libgpu_packets.h"
#include "shared/entity.h"
#include "shared/sprite_source.h"
/* Partial game-object views jointly observed by projectile producers and callbacks.
 * Offsets and signed/unsigned access forms are retail constraints; sizes are views. */
/* Object-header slice used by actor and projectile producers; allocate_list_node sets the part pointers.
 * Actor/effect constructors install the update callback at +0x10; work begins at node +0x20. */
typedef struct ProjectileObject {
    u8 pad_00[8];
    void *position; /* position/motion part pointer, set when the node is allocated */
    void *sprite; /* sprite/frame part pointer, set when the node is allocated */
    void (*update_callback)(); /* object update callback installed by the actor or effect constructor */
} ProjectileObject;

/* Particle work at node +0x20, initialized by func_80024020 after allocate_list_node.
 * update_timed_sprite_effect handles its registration delay, fade and final animation. */
typedef struct ProjectileParticle {
    /* PAD: Bytes 0x08-0x47, 0x4E-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    struct TimedSpriteSpellBody *parent; /* parent projectile work; the child sets bit 0x8000 of its child flag word */
    s16 target_tile_x; /* target tile column; reaching both tile coordinates stops particle motion */
    s16 target_tile_y; /* target tile row; reaching both tile coordinates stops particle motion */
    u8 pad_08[0x40];
    u16 timer; /* update countdown; initially a 0..3 tick registration delay */
    s16 fade_step; /* red fade step/threshold; green and blue use one quarter of this step */
    s16 phase; /* particle phase: 0 delay, 1 fade/shrink, 2 wait for animation completion */
} ProjectileParticle;

/* Completion-flag view of an object header initialized by allocate_list_node.
 * Projectile cleanup sets bit 0x8000 at node +0x1E. */

/* Stack target-position scratch in func_80024020; filled from the selected tile and terrain height. */
typedef struct {
    Fixed1616 x; /* target X in 16.16 units; integer part is tile column * 64 + 32 */
    Fixed1616 y; /* target Y in 16.16 units; integer part is tile row * 64 + 32 */
    Fixed1616 z; /* target height in 16.16 units; terrain result or caster fallback height minus 48 world units */
    s32 rx;
    s32 ry;
    s32 rz;
} ProjectileTargetTransform;


/* Two-byte flags immediately before particle work, initialized by allocate_list_node.
 * update_timed_sprite_effect addresses this prefix with [-1] on completion. */
#endif
