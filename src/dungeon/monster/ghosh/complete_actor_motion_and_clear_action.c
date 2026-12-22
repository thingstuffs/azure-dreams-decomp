#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"

/* Restore the action callback, decrement the shared count, and clear the target flag. */
void complete_actor_motion_and_clear_action(ActorRecord *object, ObjectPosition *unused_1,
                                            SpriteFrameState *unused_2, ActorRecord *target) {
    object->unk_8C.handler = ghosh_action_resume_address;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    target->action_flags = (u16)(target->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
}
