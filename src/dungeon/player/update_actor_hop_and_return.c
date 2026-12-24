#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "engine/graphics.h"

#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Animate a hop and return to the entity's tile, then restore its facing and behavior. */
void update_actor_hop_and_return(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    PlayerActionHandler next_behavior;
    s16 frames_left;
    u16 return_duration;
    s32 target_x;
    s32 current_x;
    s32 y_work;
    s32 y_origin;
    s32 y_remaining;
    s32 y_step;

    switch (player->actor.action_phase) {
    case HOP_RETURN_WAIT:
        player->actor.action_timer--;
        if (player->actor.action_timer >= 9) {
            return;
        }
        sprite->frameTable = player_hop_frames;
        set_sprite_animation_frame(sprite, player_hop_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
        player->actor.action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        player->actor.action_phase++;
        play_sound_if_enabled(0x701);
        return;
    case HOP_RETURN_OUT:
        if (player->actor.action_timer != 0) {
            position->x.v += rcos(actor->facing + ANGLE_QUARTER_TURN) << 6;
            position->y.v += rsin(actor->facing + ANGLE_QUARTER_TURN) << 6;
            player->actor.height_offset.parts.high = (0 - rsin(player->actor.action_timer
                << 8)) >> 8;
        }
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = player_landing_frame_set;
        set_sprite_animation_frame(sprite, player_landing_frame_set[VIEW_DIRECTION(actor->facing)], 0, 1);
        player->actor.height_offset.parts.high = 0;
        player->actor.action_phase++;
        return;
    case HOP_RETURN_PAUSE:
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        sprite->frameTable = player_hop_frames;
        set_sprite_animation_frame(sprite, player_hop_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
        return_duration = 8;
        player->actor.action_timer = return_duration;
        player->actor.action_phase++;
        return;
    case HOP_RETURN_BACK:
        frames_left = player->actor.action_timer;
        if (frames_left != 0) {
            s32 y_numerator;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - 0x20;
            position->x.v += ((target_x - current_x) << 0x10) / frames_left;
            y_step = sprite->tile_y;
            y_step <<= 6;
            y_origin = position->y.w.i - 0x20;
            y_numerator = (y_step - y_origin) << 0x10;

            y_remaining = player->actor.action_timer;
            y_step = y_numerator / y_remaining;
            y_work = position->y.v + y_step;
            position->y.v = y_work;
            player->actor.height_offset.parts.high = (0 - rsin(player->actor.action_timer
                << 8)) >> 8;
        }
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        player->actor.height_offset.parts.high = 0;
        player->actor.action_phase++;
        sprite->frameTable = player_landing_frame_set;
        set_sprite_animation_frame(sprite, player_landing_frame_set[VIEW_DIRECTION(actor->facing)], 0, 1);
        return;
    case HOP_RETURN_FINISH:
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->facing = player->saved_facing;
        if (actor->flags1C & ACTOR_CARRYING) {
            next_behavior = &handle_carrying_player_input;
        } else {
            next_behavior = handle_player_input;
        }
        player->actor.action_callback.player_handler = next_behavior;
        actor->flags14 &= ~ACTOR_ATTACK_DODGED;
        player->actor.action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        player->actor.action_work.player.input_flags |= PLAYER_ON_GROUND;
        return;
    }
}
