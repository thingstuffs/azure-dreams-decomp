#include "common.h"
#include "dungeon/actor/motion.h"
#include "slus.h"
#include "dungeon/player/input.h"
#include "dungeon/actor.h"
#include "dungeon/player/action_handlers_data.h"

/* Runs the player's landing: waits for the ground and holds the animation, for 12 ticks after a fall of more than 64
 * units, else for one. Then gives control back once the animation is over or an action button is pressed. */
void advance_player_landing_recovery(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part, ActorRecord *actor)
{
    u16 value;

    switch (body->action_phase) {
    case PLAYER_LANDING_TOUCH_DOWN:
        if ((body->action_work.player.input_flags & PLAYER_ON_GROUND) == 0) {
            return;
        }
        motion->velocity_z.v = 0;
        if ((actor->creature.ground_height - actor->creature.action_param) >= 0x41) {
            start_camera_shake(8, 0x10);
            body->action_timer = 0xC;
        } else {
            body->action_timer = 1;
        }
        body->action_phase++;
    /* fallthrough */
    case PLAYER_LANDING_START:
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
