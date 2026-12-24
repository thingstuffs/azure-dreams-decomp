#include "common.h"
#include "dungeon/actor/motion.h"
#include "slus.h"
#include "dungeon/player/input.h"
#include "dungeon/actor.h"

/* ActorRecord.action_phase of the landing after a fall. */
enum PlayerLandingPhase {
    PLAYER_LANDING_FALL = 0, /* wait for the ground, set the ticks by the height */
    PLAYER_LANDING_PAUSE = 1, /* hold the frames */
    PLAYER_LANDING_RECOVER = 2, /* wait for the ticks, then for the frames or a button */
};

/* Run the actor's three-stage 0x9B step script: stage 0 arms the 0x96 timer from the 0x88/0x8A gap, stage 1 raises the part's 0x800 flag, stage 2 counts the timer down and swaps in the 0x8C table. */
void run_actor_timed_step_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part, ActorRecord *actor)
{
    u16 value;

    switch (body->action_phase) {
    case PLAYER_LANDING_FALL:
        if ((body->action_work.player.input_flags & PLAYER_ON_GROUND) == 0) {
            return;
        }
        motion->velocity_z.v = 0;
        if ((actor->ground_height - actor->action_param) >= 0x41) {
            initialize_timed_motion_step(8, 0x10);
            body->action_timer = 0xC;
        } else {
            body->action_timer = 1;
        }
        body->action_phase++;
    /* fallthrough */
    case PLAYER_LANDING_PAUSE:
        part->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;
    case PLAYER_LANDING_RECOVER:
        body->action_timer--;
        if ((body->action_timer <= 0) &&
            ((value = part->flags,
              part->flags = value & ~SPRITE_ANIM_PAUSED,
              (value & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) != 0) ||
             (has_action_input_without_modifier() != 0))) {
            body->action_callback.player_handler = update_actor_commands_and_facing;
        }
        return;
    default:
        return;
    }
}
