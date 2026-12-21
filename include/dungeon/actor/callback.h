#ifndef DUNGEON_ACTOR_CALLBACK_H
#define DUNGEON_ACTOR_CALLBACK_H

/* Actor +0x8C callbacks receive action, motion, sprite and actor context. */

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* The active monster bank supplies the default action. */
void actor_default_action_address(struct ActorRecord *body, struct ObjectPosition *position,
                                  struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* Movement entry points called by monster action dispatchers. */
void select_zu_movement(struct ActorRecord *move_data, struct ObjectPosition *context, struct SpriteFrameState *position_data, struct ActorRecord *actor_data);
void advance_stored_entity_path(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* Linked copy of select_zu_movement. */
void func_80171884(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Shared placement of finish_actor_parent_motion and select_zu_linked_motion_callback. */
void func_801736B8(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Shared placement of advance_grineut_stored_path and advance_stored_entity_path. */
void func_80172384(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif
