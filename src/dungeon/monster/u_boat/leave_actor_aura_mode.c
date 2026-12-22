#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/entity.h"
#include "dungeon/data.h"

#include "dungeon/monster/u_boat.h"
#include "engine/graphics.h"
#include "shared/actor_status_flags.h"

/* Advance a two-phase animation transition and finalize the entity state. */
void leave_actor_aura_mode(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 start_ticks;
    u16 finish_ticks;
    u8 phase;
    u8 step;
    u32 active_step;

    phase = body->action_phase;
    if (phase != 0) {
        if (phase != 1) {
            return;
        }
    } else {
        step = body->tail.scratch.u_boat.step;
        active_step = 1;
        if (step == 0 || step == active_step) {
            if (step == 0) {
                /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
                do {
                    body->tail.scratch.u_boat.step = active_step;
                } while (0);
                body->action_timer = 4U;
                sprite->frameTable = u_boat_aura_frames;
                select_sprite_entry(sprite, u_boat_aura_frames[VIEW_DIRECTION(entity->facing)],
                    0);
                if (!((sprite->flags & SPRITE_OFFSCREEN)
                      || (play_sound_if_enabled(0x801), ((sprite->flags & SPRITE_OFFSCREEN) != 0)))) {
                    return;
                }
            }
            start_ticks = body->action_timer--;
            if (((s16)start_ticks <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
                set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
                entity->flags1C |= ACTOR_HOVERING;
                body->tail.scratch.u_boat.aura_active = 0;
                body->action_state_flags |= 8;
                sprite->frameTable = uboat_default_frames;
                select_sprite_entry(sprite, uboat_default_frames[VIEW_DIRECTION(entity->facing)],
                    0);
                body->action_timer = 5;
                body->action_phase++;
                body->tail.scratch.u_boat.step++;
                if (body->tail.scratch.u_boat.state == 0) {
                    create_owner_linked_directional_object(body, motion, sprite);
                }
            }
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
    }
    finish_ticks = body->action_timer--;
    if (((s16)finish_ticks <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
        sprite->depth_bias = 0;
        body->action_callback.handler = update_actor_turn_and_action;
        clear_slots_of_type(entity, STATUS_NO_TILE_OCCUPANCY);
        if (body->tail.scratch.u_boat.mode == 0) {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        try_move_actor_to_valid_position(body, motion, sprite, entity);
    }
}
