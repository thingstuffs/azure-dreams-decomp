#include "dungeon/actor/movement_path_g00371.h"
#include "shared/actor_status_flags.h"
#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/player/object.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/actor/state_ids.h"

/* Update airborne movement toward a map tile and finish the landing transition. */
void update_actor_landing(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 direction_aux[2];
    SpriteSourceEntry **animation_table;
    s32 frames_left;
    s32 target_x;
    s32 velocity_x;
    s32 target_y;
    s32 actor_flags;
    s32 current_x;
    s32 current_y;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= 8;
        transform->velocity_z.v = -0x100000;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        body->action_data.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        frames_left = body->action_timer;
        body->height_offset.value = (s32) (body->height_offset.value
            - body->action_data.height);
        if (frames_left != 0) {
            target_x = sprite->tile_x << 6;
            current_x = transform->x.w.i - 0x20;
            velocity_x = (s32) ((target_x - current_x) << 0x10) / frames_left;
            current_y = transform->y.w.i - 0x20;
            transform->velocity_x.v = velocity_x;
            target_y = sprite->tile_y << 6;
            transform->velocity_y.v = ((s32) ((target_y - current_y)
                << 0x10) / body->action_timer);
            body->action_data.height = (s32) (body->action_data.height
                + transform->velocity_z.v);
            transform->velocity_z.v += 0x48000;
        }
        body->height_offset.value = (s32) (body->height_offset.value
            + body->action_data.height);
        if (body->action_timer < 2) {
            body->height_offset.value = 0;
            body->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= 0xFFF7;
            transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
            set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
            animation_table = actor_action_frames;
            sprite->frameTable = animation_table;
            select_record_entry_and_value(sprite, animation_table[VIEW_DIRECTION(actor->facing)], 0);
            body->action_phase++;
        }
    /* fallthrough */
    default:
        body->action_timer--;
        if ((s16)body->action_timer <= 0) {
            transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
            set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, 4);
            advance_status_timers(actor);
            if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
                g_dungeon_status.activity_counts.parts.pending_movement_count--;
            }
            actor_flags = actor->flags1C;
            if (!(actor_flags & ACTOR_PLAYER_SIDE)) {
                if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                    if (actor_flags & ACTOR_PLAYER_AWARE) {
                        actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                            sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux[0]);
                    }
                }
            }
            if (check_actor_floor_trap(sprite, actor) > 0) {
                body->action_callback.handler = update_actor_facing_animation;
                on_actor_status_updated(actor);
            }
        }
    }
}

