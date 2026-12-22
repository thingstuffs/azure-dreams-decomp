#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "shared/dungeon_status.h"

/* Advance the timed motion sequence and select its continuation when status flags allow. */
void advance_timed_motion_continuation(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *status, ActorRecord *owner)
{
    s32 state;
    s32 owner_flags;
    u16 state_ticks;
    u8 next_state;

    state = actor->action_phase;
    switch (state) {
    case 0:
        state_ticks = actor->action_timer - 1;
        actor->action_timer = state_ticks;
        if ((state_ticks << 16) > 0) {
            return;
        }
        motion->velocity_z.v = 0xFFEA0000;
        next_state = actor->action_phase;
        actor->action_timer = 0;
        next_state++;
        actor->action_phase = next_state;
        return;
    case 1:
        state_ticks = actor->action_timer + 1;
        actor->action_timer = state_ticks;
        if ((actor->unk_A0.parts.high & 0x10) == 0) {
            return;
        }
        if ((s16)state_ticks < 4) {
            return;
        }
        motion->velocity_z.v = 0;
        next_state = actor->action_phase;
        next_state++;
        actor->action_phase = next_state;
        return;
    case 2:
        if ((status->flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        owner_flags = owner->flags1C;
        if (owner_flags & 0x200000) {
            owner->flags1C = owner_flags & 0xFFDFFFFF;
            g_dungeon_status.flags |= 0x412;
            process_unflagged_linked_entries_alt(owner->next_actor_header);
            process_unflagged_linked_entries(owner->next_actor_header);
        }
        actor->unk_8C.handler = update_actor_commands_and_facing;
        return;
    }
}
