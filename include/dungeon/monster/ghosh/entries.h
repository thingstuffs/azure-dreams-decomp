#ifndef DUNGEON_MONSTER_GHOSH_ENTRIES_H
#define DUNGEON_MONSTER_GHOSH_ENTRIES_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Entry points of the main and boss action dispatchers in this image. */
void ghosh_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void ghosh_motion_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Path advance and action installation. */
void func_8016FA84(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_8017092C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void func_8016E264(void);
void func_8016D11C(void) __attribute__((noreturn));
void D_80170D60(void *, struct ObjectPosition *, struct SpriteFrameState *);
extern u8 ghosh_conditional_item_sprite_source[];

extern struct CameraRotationTarget ghosh_camera_rotation_target;
extern u8 ghosh_frame_set[];

#endif
