#ifndef DUNGEON_MONSTER_GHOSH_ENTRIES_H
#define DUNGEON_MONSTER_GHOSH_ENTRIES_H
#include "shared/sprite_part_command.h"

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void no_op_ghosh_hook(struct ActorRecord *unused_body, struct ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor);

/* Script commands. The controller passes four words; a routine lists those that it reads. */
void schedule_player_frame_change(void);
void create_scripted_u_boat_actor(void);
void end_ghosh_scene_and_relink_familiars(void);
void start_ghosh_scene_and_unlink_familiars(void);
void store_resident_table_byte(s32 offset, s32 value);
void end_selfi_scene_and_relink_familiars(void);

/* Path advance and action installation. */
void advance_actor_path(struct ActorRecord *body, struct ObjectPosition *position,
                        struct SpriteFrameState *sprite, struct ActorRecord *actor);
s16 begin_ghosh_front_attack(struct ActorRecord *body, struct ObjectPosition *position,
                             struct SpriteFrameState *sprite, struct ActorRecord *actor);
void func_8016FA84(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_8017092C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void func_8016E264(void);
extern SpritePartCommand ghosh_conditional_item_sprite_source[];

extern struct Vec3s ghosh_camera_rotation_target;
extern u8 ghosh_pulunpa_direction_frames[];

/* The companion creator installs the facing update in the node. */
void update_facing_sprite_actor(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

struct GhoshTrailFade;
void tick_scaled_rgb_fade(struct GhoshTrailFade *fade, struct ObjectPosition *position);

#endif
