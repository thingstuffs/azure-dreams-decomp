#ifndef DUNGEON_MONSTER_GHOSH_ENTRIES_H
#define DUNGEON_MONSTER_GHOSH_ENTRIES_H
#include "shared/sprite_part_command.h"

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Entry points of the main and boss action dispatchers in this image. */
void ghosh_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void ghosh_motion_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void no_op_ghosh_hook(struct ActorRecord *unused_body, struct ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor);

/* Script commands receive four words from the controller. */
void create_black_sprite_at_view_reference(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void create_scripted_ghosh_actor(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void leave_map_screen_and_release_objects(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void reset_map_state_and_process_entries(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void store_resident_table_byte(s32 offset, s32 value, s32 unused_2, s32 unused_3);
void teardown_boss_secondary_state(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

/* Path advance and action installation. */
void advance_actor_path(struct ActorRecord *body, struct ObjectPosition *position,
                        struct SpriteFrameState *sprite, struct ActorRecord *actor);
s32 begin_ghosh_front_attack(struct ActorRecord *body, struct ObjectPosition *position,
                             struct SpriteFrameState *sprite, struct ActorRecord *actor);
void func_8016FA84(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_8017092C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void func_8016E264(void);
void D_80170D60(void *, struct ObjectPosition *, struct SpriteFrameState *);
extern SpritePartCommand ghosh_conditional_item_sprite_source[];

extern struct CameraRotationTarget ghosh_camera_rotation_target;
extern u8 ghosh_frame_set[];

/* The companion creator installs the facing update in the node. */
void update_facing_sprite_actor(struct ActorRecord *actor, struct ObjectPosition *unused_position,
                                struct SpriteFrameState *sprite);
void D_801714B0(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

struct GhoshTrailFade;
void tick_scaled_rgb_fade(struct GhoshTrailFade *fade, struct ObjectPosition *position);

#endif
