#ifndef DUNGEON_H
#define DUNGEON_H
struct ActorRecord;
/* Prototypes of the functions defined in src/dungeon/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct ActionState;
struct ActorMotion;
struct PairAction;
struct S_800C9F34_3;

/* func_8009A590.c */
s16 get_byte_coordinate_chebyshev_distance(s32 start_x, s32 start_y, s32 end_x, s32 end_y);

/* func_800A46D8.c */
s32 has_direct_actor_sprite_frames(ActorRecord *record);

/* func_800A4F54.c */
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);

/* func_800A4FF4.c */
void apply_actor_delta_and_cap_value(ActorRecord *body, struct ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* func_800C47D4.c */
void dispatch_actor_behavior_state(ActorRecord *actor_state, s32 context, SpriteFrameState *sprite, ActorRecord *entity);

/* func_800C497C.c */
void advance_actor_along_path_points(ActorRecord *body, s32 unused, SpriteFrameState *sprite, ActorRecord *actor);

/* func_800D7364.c */
struct MenuTableSetup;
void initialize_nine_entry_links(struct MenuTableSetup *setup, s32 enable_flag);

/* func_800D7484.c */
s32 run_object_setup_and_finalize(struct MenuTableSetup *setup, s32 context);

/* func_80F908F4.c */
#include "dungeon/actor/hit_reaction_slot_f.h"

/* func_80F90A60.c */
#include "dungeon/actor/timed_visual_slot_f.h"

/* func_8100E664.c */
void restore_bank_actor_callback(struct PairAction *actor, ObjectPosition *motion, SpriteFrameState *sprite, struct ActorRecord *entity);

/* func_8127E460.c */
void reset_state_occupied_entries(void);

/* func_81328A1C.c */
#include "dungeon/system/reserved_hook.h"

/* func_81329928.c */
#include "dungeon/system/reserved_hook_alt.h"

#endif
