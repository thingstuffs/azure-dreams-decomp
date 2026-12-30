#include "common.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Advance movement to the target tile, updating height and scale until complete. */
s32 update_actor_hop_and_grow(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s32 current_y;
    s32 height_offset;
    s32 current_x;
    s32 move_frames;
    u16 scale;

    switch (body->action_phase) {
    case ACTOR_SCALED_HOP_BEGIN:
        body->action_timer = 16;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        if ((GAME_STATE->log.head.flags & LOG_RESTORE) != 0) {
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            sprite->scale_x = ONE;
            sprite->scale_y = ONE;
            body->action_phase = ACTOR_SCALED_HOP_DONE;
        } else {
            body->action_phase++;
            actor->creature.action_param = 0x800 / body->action_timer;
        }
        return 0;

    case ACTOR_SCALED_HOP_MOVE:
        if ((body->action_timer + 2) >= 16) {
            position->velocity_x.v = position->velocity_y.v = 0;
        } else {
            move_frames = body->action_timer - 2;
            if (move_frames > 0) {
                current_y = position->y.w.i;
                current_y -= TILE_SIZE / 2;
                position->velocity_x.v =
                    ((tile_origin(sprite->tile_x) - (current_x = position->x.w.i - TILE_SIZE / 2)) << 16) / move_frames;
                position->velocity_y.v = ((tile_origin(sprite->tile_y) - current_y) << 16) / (body->action_timer - 2);
            } else {
                position->velocity_x.v = position->velocity_y.v = 0;
                set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            }
        }
        if (body->action_timer != 0) {
            position->velocity_z.v = ((-(rsin(body->action_timer << 6) >> 4) -
                                       (height_offset = body->height_offset.parts.high - HOVER_HEIGHT))
                                      << 16) /
                                     body->action_timer;
        }
        scale = sprite->scale_x + actor->creature.action_param;
        sprite->scale_x = scale;
        sprite->scale_y = scale;
        body->action_timer--;
        if (body->action_timer < 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            body->height_offset.parts.high = HOVER_HEIGHT;
            body->action_phase++;
        }
        return 0;

    case ACTOR_SCALED_HOP_DONE:
        return 1;

    default:
        return 0;
    }
}
