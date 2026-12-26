#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"

/* Advance the timed motion sequence and select its continuation when status flags allow. */
void advance_timed_motion_continuation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 owner_flags;
    s16 state_ticks;

    switch (body->action_phase) {
    case FROG_JUMP_WAIT:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_z.v = WORLD_UNITS(-22);
        body->action_timer = 0; body->action_phase++;
        return;
    case FROG_JUMP_AIRBORNE:
        state_ticks = ++body->action_timer;
        if ((body->action_work.player.input_flags & PLAYER_ON_GROUND) == 0) {
            return;
        }
        if (state_ticks < 4) {
            return;
        }
        motion->velocity_z.v = 0;
        body->action_phase++;
        return;
    case FROG_JUMP_FINISH:
        if ((sprite->flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        owner_flags = actor->flags1C;
        if (owner_flags & ACTOR_THROW_ACTIVE) {
            actor->flags1C = owner_flags & ~ACTOR_THROW_ACTIVE;
            g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            process_unflagged_linked_entries_alt(actor->next_actor_header);
            process_unflagged_linked_entries(actor->next_actor_header);
        }
        body->action_callback.player_handler = update_actor_commands_and_facing;
        return;
    }
}
