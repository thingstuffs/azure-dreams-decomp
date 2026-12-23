#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/entity.h"
#include "dungeon/data.h"

#include "dungeon/monster/u_boat.h"
#include "engine/graphics.h"
#include "shared/actor_status_flags.h"

/* Brings U-Boat up to hover again and gives it a tile. In mode 0 the surfacing is the whole action; otherwise the
 * ordered action stays pending and follows. */
void surface_u_boat(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 start_ticks;
    s16 finish_ticks;

    switch (body->action_phase) {
    case 0:
        switch (body->tail.scratch.u_boat.step) {
        case 0:
            body->tail.scratch.u_boat.step++;
            body->action_timer = 4U;
            sprite->frameTable = uboat_surface_frames;
            select_sprite_entry(sprite, uboat_surface_frames[VIEW_DIRECTION(entity->facing)],
                0);
            if (!((sprite->flags & SPRITE_OFFSCREEN)
                  || (play_sound_if_enabled(0x801), ((sprite->flags & SPRITE_OFFSCREEN) != 0)))) {
                return;
            }
            /* fallthrough */
        case 1:
            start_ticks = body->action_timer--;
            if ((start_ticks <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
                set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
                entity->flags1C |= ACTOR_HOVERING;
                body->tail.scratch.u_boat.submerged = 0;
                body->action_state_flags |= ACTION_NO_GRAVITY;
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
        /* fallthrough */
    case 1:
        finish_ticks = body->action_timer--;
        if ((finish_ticks <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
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
}
