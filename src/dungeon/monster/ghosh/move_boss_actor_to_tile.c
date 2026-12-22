#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "engine/graphics.h"

typedef struct S_80047784 S_80047784;


struct SpriteFrameState;
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/actor/state/advance_status_timers_api.h"
struct ActorRecord; struct Rec_D_80082E80; 

#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Updates movement toward a tile and completes the timed action. */
void move_boss_actor_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 facing_aux;
    s32 frames_left;
    s32 next_frame;
    s32 x_step;
    s32 status_flags;
    s32 height;
    s32 y_offset;
    s32 entity_flags;
    u16 action_timer;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= 8;
        entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        body->action_count = 5;
        body->action_data.height = 0;
        body->action_phase++;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_count;
        body->height_offset.value = (s32) (body->height_offset.value - body->action_data.height);
        if (frames_left != 0) {
            s32 x_offset;
            x_step = sprite->tile_x;

            x_offset = motion->x.w.i;
            x_step <<= 6;
            x_offset -= 0x20;

            x_step = (s32) ((x_step - x_offset) << 0x10) / frames_left;
            y_offset = motion->y.w.i - 0x20;
            motion->velocity_x.v = x_step;
            motion->velocity_y.v = ((s32) (((sprite->tile_y << 6) - y_offset) << 0x10) / body->action_count);
            body->action_data.height = (s32) ((0 - rsin(body->action_count * 0x199)) << 0xA);
        }
        height = body->height_offset.value;
        height += body->action_data.height;
        next_frame = --body->action_count;
        body->height_offset.value = height;
        if ((s16)next_frame < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= 0xFFF7;
            entity->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fall through */
    case ACTOR_HOP_LAND:
        if (entity->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= 0xFFF7;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            body->action_phase++;
        }
        break;
    case ACTOR_HOP_RECOVER:
        if (sprite->frameTable != ghosh_direction_frames) {
            sprite->frameTable = ghosh_direction_frames;
            select_sprite_entry(sprite, ghosh_direction_frames[VIEW_DIRECTION(entity->facing)], 0);
        }
        break;
    }
    body->action_timer--;
    if ((s16)body->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        advance_status_timers(entity);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        entity_flags = entity->flags1C;
        if (entity_flags & ACTOR_PLAYER_SIDE) {
            status_flags = entity->action_flags;
            if (status_flags & ACTOR_ACTION_PENDING) {
                entity->action_flags = status_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(entity_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (entity_flags & ACTOR_PLAYER_AWARE) {
                    entity->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &facing_aux);
                }
            }
        }
        if (check_actor_floor_trap(sprite, entity) > 0) {
            body->action_callback.handler = update_boss_actor_action;
            on_actor_status_updated(entity);
        }
    }
}
