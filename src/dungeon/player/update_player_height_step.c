#include "shared/dungeon_actor_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/level.h"
#include "dungeon/player/item.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/audio_commands.h"

/* Updates movement toward a target tile and advances the actor's animation state. */
void update_player_height_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 phase_or_velocity;
    s32 launch_state;

    switch (body->action_phase) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            launch_state = body->action_phase;
            if (launch_state == PLAYER_HOP_BEGIN) {
                position->velocity_z.v = WORLD_UNITS(-16);
            } else {
                phase_or_velocity = PLAYER_HOP_LOW_BEGIN;
                if (launch_state != phase_or_velocity) {
                    phase_or_velocity = -0x140000;
                } else {
                    phase_or_velocity = -0x80000;
                }
                position->velocity_z.v = phase_or_velocity;
            }
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
            sprite->frameTable = player_height_step_frames;
            set_sprite_animation_frame(sprite, player_height_step_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            body->action_phase++;
            play_sound_if_enabled(AUDIO_JUMP);
            return;
        }
    /* fallthrough */
    default:
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) /
                                     g_dungeon_status.movement_frames_left;
            position->velocity_y.v = (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) /
                                     g_dungeon_status.movement_frames_left;
        }
        g_dungeon_status.movement_frames_left--;
        if (g_dungeon_status.movement_frames_left <= 0) {
            g_dungeon_status.movement_frames_left = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            if (body->action_phase >= PLAYER_HOP_HIGH_BEGIN) {
                sprite->frameTable = player_landing_direction_frames;
                set_sprite_animation_frame(sprite,
                                           player_landing_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                           PLAYER_SPRITE_SLOT);
                body->action_phase++;
                g_dungeon_status.movement_frames_left = 1;
                return;
            }
            if (collect_ground_item(body, position, sprite, actor) > 0) {
                body->action_callback.player_handler = handle_player_input;
            }
            return;
        }
        return;
    case PLAYER_HOP_HIGH_LAND:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            g_dungeon_status.movement_frames_left = 0;
            if (collect_ground_item(body, position, sprite, actor) > 0) {
                body->action_callback.player_handler = handle_player_input;
            }
            return;
        }
        return;
    }
}
