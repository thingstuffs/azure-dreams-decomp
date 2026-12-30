#include "common.h"
#include "dungeon/actor/motion.h"
#include "slus.h"
#include "dungeon/player/input.h"
#include "dungeon/actor.h"
#include "dungeon/player/action_handlers_data.h"

/* On landing, pause the animation for 12 ticks after a drop over 64 units or one tick otherwise. Then return control
 * when the animation ends, the sprite is off screen or an unmodified action input is detected. */
void advance_player_landing_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                     ActorRecord *actor) {
    u16 sprite_flags;

    switch (body->action_phase) {
    case PLAYER_LANDING_TOUCH_DOWN:
        if ((body->action_work.player.input_flags & PLAYER_ON_GROUND) == 0) {
            return;
        }
        position->velocity_z.v = 0;
        if ((actor->creature.ground_height - actor->creature.action_param) >= 0x41) {
            start_camera_shake(8, 0x10);
            body->action_timer = 12;
        } else {
            body->action_timer = 1;
        }
        body->action_phase++;
    /* fallthrough */
    case PLAYER_LANDING_START:
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;
    case PLAYER_LANDING_RECOVER:
        body->action_timer--;
        if ((body->action_timer <= 0) &&
            ((sprite_flags = sprite->flags,
              sprite->flags = sprite_flags & ~SPRITE_ANIM_PAUSED,
              (sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) != 0) ||
             (has_action_input_without_modifier() != 0))) {
            body->action_callback.player_handler = update_actor_commands_and_facing;
        }
        return;
    default:
        return;
    }
}
