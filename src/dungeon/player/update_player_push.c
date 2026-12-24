#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/effect/state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/terrain_surface_height_api.h"



   /* The player push update reads the attached object from the player record. */

s16 has_action_input_without_modifier(); /* Declared without a prototype: it takes no argument or one that is ignored. */

/* Updates actor movement and animation through the action states. */
void update_player_push(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 settle_frames;
    s32 heading_or_coord;
    u16 anim_flags;
    ActorRecord *attachment;
    ActorRecord *pushed;
    DungeonGlobalStatus *move_state;
    u16 action_flags;

    switch (player->actor.action_phase) {
    case PLAYER_PUSH_IN_VAIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (sprite->frameTable != player_push_loop_frames) {
                sprite->frameTable = player_push_loop_frames;
                set_sprite_animation_frame(sprite, player_push_loop_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
                return;
            }
        } else {
            heading_or_coord = resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags, &actor->facing) << 0x10;
            if ((heading_or_coord >> 0x10) == 0xFFF) {
                return;
            }
            if (FACING_DIRECTION(actor->facing) == ((heading_or_coord >> 0x19) & 7)) {
                return;
            }
            if (has_action_input_without_modifier(heading_or_coord) == 0) {
                return;
            }
        }
        player->actor.action_callback.player_handler = handle_player_input;
        return;
    case PLAYER_PUSH_LEAN:
        motion->velocity_x.w.i = dir_step_x[FACING_DIRECTION(actor->facing)] * 8;
        motion->velocity_y.w.i = dir_step_y[FACING_DIRECTION(actor->facing)] * 8;
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = player_push_frames;
        set_sprite_animation_frame(sprite, player_push_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
        attachment = player->unk_124;
        attachment->flags1C |= ACTOR_PUSH_PENDING;
        attachment = player->unk_124;
        attachment->movement_facing = actor->facing;
        pushed = player->unk_124;
        pushed->target = actor;
        player->actor.action_phase++;
        return;
    case PLAYER_PUSH_SHOVE:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = player_push_move_direction_frames;
            set_sprite_animation_frame(sprite, player_push_move_direction_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
            player->actor.action_phase++;
        }
    /* fallthrough */
    case PLAYER_PUSH_MOVE:
        move_state = &g_dungeon_status;
        if (move_state->movement_frames_left != 0) {
            s32 x_delta;
            s32 x_offset;
            s32 delta_3;
            s32 y_offset;

            heading_or_coord = motion->x.w.i;
            x_delta = tile_origin(sprite->tile_x);
            x_offset = dir_step_x[FACING_DIRECTION(actor->facing)] * 0x10;
            x_offset += 0x20;
            x_delta += x_offset;
            x_delta -= heading_or_coord;
            motion->velocity_x.v = (x_delta
                << 0x10) / move_state->movement_frames_left;
            heading_or_coord = motion->y.w.i;
            delta_3 = tile_origin(sprite->tile_y);
            y_offset = dir_step_y[FACING_DIRECTION(actor->facing)] * 0x10;
            y_offset += 0x20;
            delta_3 += y_offset;
            delta_3 -= heading_or_coord;
            motion->velocity_y.v = (delta_3
                << 0x10) / move_state->movement_frames_left;
        }
        if (!(move_state->movement_frames_left & 3)) {
            spawn_opposite_offset_effect(motion, actor->facing);
        }
        move_state->movement_frames_left--;
        if (move_state->movement_frames_left > 0) {
            return;
        }
        move_state->movement_frames_left = 0;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sprite->frameTable = player_push_loop_frames;
        set_sprite_animation_frame(sprite, player_push_loop_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
        player->actor.action_timer = 2;
        player->actor.action_phase = PLAYER_PUSH_SETTLE;
        return;
    case PLAYER_PUSH_SETTLE:
        settle_frames = player->actor.action_timer;
        if (settle_frames != 0) {
            s32 x_delta;
            s32 current_x;
            s32 y_delta;
            s32 current_y;

            x_delta = sprite->tile_x << 6;
            current_x = motion->x.w.i;
            current_x -= TILE_SIZE / 2;
            x_delta -= current_x;
            motion->velocity_x.v = (x_delta << 0x10) / settle_frames;
            current_y = motion->y.w.i;
            current_y -= TILE_SIZE / 2;
            y_delta = tile_origin(sprite->tile_y);
            y_delta -= current_y;
            motion->velocity_y.v = (y_delta
                << 0x10) / player->actor.action_timer;
            if (player->actor.action_timer != 0) {
                player->actor.action_timer--;
                if (player->actor.action_timer == 0) {
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                }
            }
        }
        anim_flags = sprite->flags;
        if (!(anim_flags & SPRITE_OFFSCREEN)) {
            if (!(anim_flags & SPRITE_ANIM_DONE)) {
                return;
            }
            if (player->actor.action_timer != 0) {
                return;
            }
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        process_unflagged_linked_entries_alt(actor->next_actor_header);
        process_unflagged_linked_entries(actor->next_actor_header);
        action_flags = g_dungeon_status.flags;
        action_flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        g_dungeon_status.flags = action_flags;
        player->actor.action_callback.player_handler = handle_player_input;
        return;
    default:
        return;
    }
}
