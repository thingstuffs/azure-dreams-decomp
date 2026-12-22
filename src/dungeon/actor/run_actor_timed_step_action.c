#include "common.h"
#include "dungeon/actor/motion.h"
#include "slus.h"
#include "dungeon/player/input.h"
#include "dungeon/actor.h"

/* Run the actor's three-stage 0x9B step script: stage 0 arms the 0x96 timer from the 0x88/0x8A gap, stage 1 raises the part's 0x800 flag, stage 2 counts the timer down and swaps in the 0x8C table. */
void run_actor_timed_step_action(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *part, ActorRecord *range)
{
    s32 state;
    u16 countdown;
    u16 value;

    state = actor->action_phase;

    switch (state) {
    case 0:
        if ((actor->unk_A0.parts.high & 0x10) == 0) {
            return;
        }
        motion->velocity_z.v = 0;
        if ((range->ground_height - range->unk_8A) >= 0x41) {
            initialize_timed_motion_step(8, 0x10);
            actor->action_timer = 0xC;
        } else {
            actor->action_timer = 1;
        }
        actor->action_phase = actor->action_phase + 1;
    /* fallthrough */
    case 1:
        part->flags = part->flags | SPRITE_ANIM_PAUSED;
        actor->action_phase = actor->action_phase + 1;
        return;
    case 2:
        countdown = actor->action_timer - 1;
        actor->action_timer = countdown;
        if (((s32)(countdown << 16) <= 0) &&
            ((value = part->flags,
              part->flags = value & ~SPRITE_ANIM_PAUSED,
              (value & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) != 0) ||
             (has_action_input_without_modifier() != 0))) {
            actor->unk_8C.handler = update_actor_commands_and_facing;
        }
        return;
    default:
        return;
    }
}
