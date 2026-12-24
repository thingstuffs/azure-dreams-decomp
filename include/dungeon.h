#ifndef DUNGEON_H
#define DUNGEON_H
struct ActorRecord;
/* Prototypes of the functions defined in src/dungeon/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct ActionState;
struct ActorMotion;

/* func_8009A590.c */
s16 get_byte_coordinate_chebyshev_distance(s32 start_x, s32 start_y, s32 end_x, s32 end_y);

/* func_800A4F54.c */

/* func_800C47D4.c */
void dispatch_actor_behavior_state(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

/* func_80F90A60.c */
#include "dungeon/actor/timed_visual_slot_f.h"

/* func_8100E664.c */
void update_garuda_abduct_slot_f(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

/* func_8127E460.c */
void reset_and_release_beldo_effect_slots_variant(void);

/* func_81328A1C.c */
#include "dungeon/system/reserved_hook.h"

/* func_81329928.c */
#include "dungeon/system/reserved_hook_alt.h"

#endif
