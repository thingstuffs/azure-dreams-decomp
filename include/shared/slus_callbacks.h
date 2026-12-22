#ifndef SHARED_SLUS_CALLBACKS_H
#define SHARED_SLUS_CALLBACKS_H

/* SLUS functions whose address the overlays pass around, declared once. project_sprite_chain is the callback
 * that dungeon and town code hands to register_node; it walks a group's entry chain. Its third argument is
 * the node's SpriteFrameState (ObjectNodeHeader.sprite). */
struct ObjectPosition;
struct SpriteFrameState;

/* Draw callback for sprite groups: walks a body's chain of linked nodes, projecting each visible sprite. */
int project_sprite_chain(void *group_data, struct ObjectPosition *position, struct SpriteFrameState *sprite, int unused);

/* project_sprite_chain at 0x80045340. */
int sprite_chain_projector_address(void *, struct ObjectPosition *, struct SpriteFrameState *, int);

#endif
