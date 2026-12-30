#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/motion.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "sdk/libgte.h"
#include "dungeon/actor.h"
#include "dungeon/globals.h"
#include "shared/actor_status_flags.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/state_ids.h"

/* Move toward the target while shrinking, then mark the animation complete. */
s32 update_actor_hop_and_shrink(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s32 move_frames;
    s16 frames_left;
    s32 height_offset;
    u16 scale_value;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_SCALED_HOP_BEGIN:
        body->action_timer = 16;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        if (GAME_STATE->log.head.flags & LOG_RESTORE) {
            body->action_phase = ACTOR_SCALED_HOP_DONE;
            break;
        }
        actor->creature.action_param = 0x800 / body->action_timer;
        body->action_phase++;
        break;
    case ACTOR_SCALED_HOP_MOVE:
        move_frames = body->action_timer - 2;
        if (move_frames > 0) {
            ObjectPosition *target = &view_reference_entity;

            position->velocity_x.v =
                ((target->x.w.i - position->x.w.i) << 16) / move_frames;
            position->velocity_y.v =
                ((target->y.w.i - position->y.w.i) << 16) /
                (body->action_timer - 2);
        } else {
            ObjectPosition *target = &view_reference_entity;

            position->velocity_x.v = position->velocity_y.v = 0;
            position->x.w.i = target->x.w.i;
            position->y.w.i = target->y.w.i;
        }

        frames_left = body->action_timer;
        if (frames_left != 0) {
            s16 *target_height;

            /* BYTES: Read straight from the variable, the code differs. */
            target_height = &actor_hop_target_height;
            height_offset = rsin(frames_left << 6) >> 4;
            position->velocity_z.v =
                ((*target_height - height_offset - position->z.w.i) << 16) /
                body->action_timer;
        }

        scale_value = sprite->scale_x - actor->creature.action_param;
        sprite->scale_x = scale_value;
        sprite->scale_y = scale_value;

        body->action_timer--;
        if (body->action_timer < 0) {
            s32 *velocity = &position->velocity_z.v;

            *velocity = 0;
            actor->creature.ground_height = actor_hop_target_height;
            position->z.w.i = actor_hop_target_height;
            body->height_offset.parts.high = 0;
            body->action_phase++;
            break;
        }
        break;
    case ACTOR_SCALED_HOP_DONE:
        sprite->scale_x = sprite->scale_y = 0;

        actor_flags = actor->creature.state_flags;

        actor_flags |= ACTOR_SHRINK_DONE;
        actor->creature.state_flags = actor_flags;
        break;
    }
    return 0;
}
