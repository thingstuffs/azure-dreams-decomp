#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor.h"
#include "m2c_compat.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/ghosh.h"

/* extern */
extern void ghosh_action_resume_address();


/* Runs the follow-up handler and assigns the shared record data when the check succeeds. */
void finish_linked_actor_motion(ActorRecord *record, ObjectPosition *check_context, SpriteFrameState *source, ActorRecord *target) {
    if (update_linked_actor_motion(record, check_context, source, target) != 0) {
        check_actor_floor_trap(source, target);
        record->unk_8C.handler = &ghosh_action_resume_address;
    }
}
