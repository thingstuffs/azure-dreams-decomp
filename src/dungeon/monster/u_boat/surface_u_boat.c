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
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the way up. */
enum UBoatSurfacePhase {
    U_BOAT_SURFACE_RISE = 0, /* play the surface frames in the steps of scratch.u_boat.step */
    U_BOAT_SURFACE_FINISH = 1, /* wait six ticks or until the frames end, take the tile again, give control back */
};

/* Brings U-Boat up to hover again and gives it a tile. In mode 0 the surfacing is the whole action; otherwise the
 * ordered action stays pending and follows. */
void update_u_boat_surface(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 start_ticks;
    s16 finish_ticks;

    switch (body->action_phase) {
    case U_BOAT_SURFACE_RISE:
        switch (body->tail.scratch.u_boat.step) {
        case U_BOAT_RISE_BEGIN:
            body->tail.scratch.u_boat.step++;
            body->action_timer = 4U;
            SELECT_VIEW_FRAMES(sprite, uboat_surface_frames, actor->creature.facing);
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                play_sound_if_enabled(AUDIO_SURFACE);
                if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                    return;
                }
            }
            /* fallthrough */
        case U_BOAT_RISE_WAIT:
            start_ticks = body->action_timer--;
            if ((start_ticks <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
                set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
                actor->creature.state_flags |= ACTOR_HOVERING;
                body->tail.scratch.u_boat.submerged = U_BOAT_SURFACED;
                body->action_state_flags |= ACTION_NO_GRAVITY;
                SELECT_VIEW_FRAMES(sprite, uboat_direction_frames, actor->creature.facing);
                body->action_timer = 5;
                body->action_phase++;
                body->tail.scratch.u_boat.step++;
                if (body->tail.scratch.u_boat.sprite_copy_count == 0) {
                    create_owner_linked_directional_object(body, position, sprite);
                }
            }
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        /* fallthrough */
    case U_BOAT_SURFACE_FINISH:
        finish_ticks = body->action_timer--;
        if ((finish_ticks <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->depth_bias = 0;
            body->action_callback.handler = update_u_boat_turn;
            end_actor_status_effects(actor, STATUS_NO_TILE_OCCUPANCY);
            if (body->tail.scratch.u_boat.mode == U_BOAT_SURFACE_ONLY) {
                g_dungeon_status.active_actor = NULL;
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
            try_move_actor_to_valid_position(body, position, sprite, actor);
        }
    }
}
