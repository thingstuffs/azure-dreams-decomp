#ifndef SHARED_SLUS_CALLBACKS_H
#define SHARED_SLUS_CALLBACKS_H

/* SLUS functions whose ADDRESS the overlays pass around, declared once.  The decompiler first saw these as data
 * (`extern u8 D_80045340[];`, `&D_80045340`): no row ever loads or stores through them, and the retail bytes at the
 * address are code (0x80045340: addiu $sp,-32 / sw $s0 ...), defined by slus/w_80045340.
 * project_sprite_chain: the callback 442 dungeon/town rows hand to func_8004491C (effect/particle registration); it walks
 * a group's entry chain (see slus/w_80045340).  The third argument is the node's SpriteFrameState (ObjectNodeHeader.sprite). */
struct ObjectPosition;
struct SpriteFrameState;

/* Draw callback for sprite groups: walks a body's chain of linked nodes, projecting each visible sprite. */
int project_sprite_chain(void *group_data, struct ObjectPosition *position, struct SpriteFrameState *sprite, int unused);

/* project_sprite_chain at 0x80045340. */
int sprite_chain_projector_address(void *, struct ObjectPosition *, struct SpriteFrameState *, int);

#endif
