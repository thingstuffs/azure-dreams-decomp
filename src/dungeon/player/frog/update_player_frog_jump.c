#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"

/* Run the frog form's jump on the spot: wait, jump, and after landing, the animation and pending actions, give
 * control back. */
void update_player_frog_jump(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 owner_flags;
    s16 state_ticks;

    switch (body->action_phase) {
    case FROG_JUMP_WAIT:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_z.v = WORLD_UNITS(-22);
        body->action_timer = 0;
        body->action_phase++;
        return;
    case FROG_JUMP_AIRBORNE:
        state_ticks = ++body->action_timer;
        if ((body->action_work.player.input_flags & PLAYER_ON_GROUND) == 0) {
            return;
        }
        if (state_ticks < 4) {
            return;
        }
        position->velocity_z.v = 0;
        body->action_phase++;
        return;
    case FROG_JUMP_FINISH:
        if ((sprite->flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        owner_flags = actor->creature.state_flags;
        if (owner_flags & ACTOR_THROW_ACTIVE) {
            actor->creature.state_flags = owner_flags & ~ACTOR_THROW_ACTIVE;
            g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
        }
        body->action_callback.player_handler = update_actor_commands_and_facing;
        return;
    }
}
