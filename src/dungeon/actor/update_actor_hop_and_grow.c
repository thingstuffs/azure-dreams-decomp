#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"





/* Advance movement to the target tile, updating height and scale until complete. */
s32 update_actor_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 current_y;
    s32 height_offset;
    s32 current_x;
    s32 move_frames;
    u16 scale;

    switch (body->action_phase) {
    case 0:
        body->action_timer = 0x10;
        actor->flags1C &= ~ACTOR_HOVERING;
        if ((GAME_STATE->log.head.flags & 2) != 0) {
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->scale_x = 0x1000;
            sprite->scale_y = 0x1000;
            body->action_phase = 2;
        } else {
            body->action_phase++;
            actor->action_param = 0x800 / body->action_timer;
        }
        return 0;

    case 1:
        if ((body->action_timer + 2) >= 0x10) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
        } else {
            move_frames = body->action_timer - 2;
            if (move_frames > 0) {
                current_y = motion->y.w.i;
                current_y -= 0x20;
                motion->velocity_x.v = (((sprite->tile_x << 6) - (current_x = motion->x.w.i - 0x20)) << 16) / move_frames;
                motion->velocity_y.v = (((sprite->tile_y << 6) - current_y) << 16) / (body->action_timer - 2);
            } else {
                motion->velocity_x.v = motion->velocity_y.v = 0;
                set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            }
        }
        if (body->action_timer != 0) {
            motion->velocity_z.v = ((-(rsin(body->action_timer << 6) >> 4) - (height_offset = body->height_offset.parts.high + 0x20))
                << 16) / body->action_timer;
        }
        scale = sprite->scale_x + actor->action_param;
        sprite->scale_x = scale;
        sprite->scale_y = scale;
        body->action_timer--;
        if ((s16) body->action_timer < 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            body->height_offset.parts.high = -0x20;
            body->action_phase++;
        }
        return 0;

    case 2:
        return 1;

    default:
        return 0;
    }
}
