#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/ghosh.h"
extern u8 ghosh_action_resume_address[];

/* Restore the action callback, decrement the shared count, and clear the target flag. */
void complete_actor_motion_and_clear_action(ActorRecord *object, ObjectPosition *unused_1,
                                            SpriteFrameState *unused_2, ActorRecord *target) {
    object->unk_8C.address = ghosh_action_resume_address;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    target->action_flags = (u16)(target->action_flags & 0x7FFF);
}
