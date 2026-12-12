#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "engine/graphics.h"

#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

/* Animate a hop and return to the entity's tile, then restore its facing and behavior. */
void update_actor_hop_and_return(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorActionHandler next_behavior;
    s16 frames_left;
    u8 phase;
    u16 return_duration;
    s32 target_x;
    s32 current_x;
    s32 y_work;
    s32 y_origin;
    s32 y_remaining;
    s32 y_step;
    u16 delay_left;
    u16 hop_frames_left;
    u16 return_frames_left;

    phase = player->actor.action_phase;
    switch (phase) {
    case 0:
        delay_left = player->actor.action_timer - 1;
        player->actor.action_timer = delay_left;
        if ((s16) delay_left >= 9) {
            return;
        }
        sprite->frameTable = player_hop_frames;
        set_sprite_animation_frame(sprite, player_hop_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
            >> 9) & 7], 0, 1);
        player->actor.action_state_flags = (u16) (player->actor.action_state_flags | 0xC);
        player->actor.action_phase = (u8) (player->actor.action_phase + 1);
        play_sound_if_enabled(0x701);
        return;
    case 1:
        if (player->actor.action_timer != 0) {
            position->x.v = (s32) (position->x.v + (rcos(actor->facing + 0x400) << 6));
            position->y.v = (s32) (position->y.v + (rsin(actor->facing + 0x400) << 6));
            player->actor.height_offset.parts.high = (s32) (0 - rsin(player->actor.action_timer
                << 8)) >> 8;
        }
        hop_frames_left = player->actor.action_timer - 1;
        player->actor.action_timer = hop_frames_left;
        if ((hop_frames_left << 0x10) > 0) {
            return;
        }
        sprite->frameTable = player_landing_frame_set;
        set_sprite_animation_frame(sprite, player_landing_frame_set[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
            >> 9) & 7], 0, 1);
        player->actor.height_offset.parts.high = 0;
        player->actor.action_phase++;
        return;
    case 2:
        if ((g_dungeon_status.active_actor) != 0) {
            return;
        }
        sprite->frameTable = player_hop_frames;
        set_sprite_animation_frame(sprite, player_hop_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
            >> 9) & 7], 0, 1);
        return_duration = 8U;
        player->actor.action_timer = return_duration;
        player->actor.action_phase++;
        return;
    case 3:
        frames_left = player->actor.action_timer;
        if (frames_left != 0) {
            target_x = sprite->tile_x << 6;
            current_x = position->x.w.i - 0x20;
            position->x.v = (s32) (position->x.v + ((target_x - current_x) << 0x10) / frames_left);
            y_step = sprite->tile_y;
            y_step <<= 6;
            y_origin = position->y.w.i - 0x20;
            {
                s32 y_numerator = (y_step - y_origin) << 0x10;

                y_remaining = player->actor.action_timer;
                y_step = y_numerator / y_remaining;
            }
            y_work = position->y.v + y_step;
            position->y.v = y_work;
            player->actor.height_offset.parts.high = (s32) (0 - rsin(player->actor.action_timer
                << 8)) >> 8;
        }
        return_frames_left = player->actor.action_timer - 1;
        player->actor.action_timer = return_frames_left;
        if ((return_frames_left << 0x10) > 0) {
            return;
        }
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        player->actor.height_offset.parts.high = 0;
        player->actor.action_phase = (u8) (player->actor.action_phase + 1);
        sprite->frameTable = player_landing_frame_set;
        set_sprite_animation_frame(sprite, player_landing_frame_set[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
            >> 9) & 7], 0, 1);
        return;
    case 4:
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (g_dungeon_status.activity_counts.parts.pending_action_count - 1);
        actor->facing = player->saved_facing;
        if (actor->flags1C & 0x100000) {
            next_behavior = &handle_carrying_player_input;
        } else {
            next_behavior = handle_player_input;
        }
        player->actor.unk_8C.handler = next_behavior;
        actor->flags14 = (s32) (actor->flags14 & 0xFFFDFFFF);
        player->actor.action_state_flags = (u16) (player->actor.action_state_flags & 0xFFF3);
        player->actor.unk_A0.parts.high = player->actor.unk_A0.parts.high | 0x10;
        return;
    }
}
