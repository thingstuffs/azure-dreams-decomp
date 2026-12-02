#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/effect/state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"



   /* ((S_80092018_0 *)arg0)->unk_124 in update_player_push */

struct D83460_VIEW { s16 pad[3]; s16 divisor[1]; };

s32 has_action_input_without_modifier(); /* Unprototyped: zero or one argument; retail replaces all incoming argument registers. */

/* Updates actor movement and animation through the action states. */
void update_player_push(ActorRecord *actor, void *motion, SpriteFrameState *sprite, ActorRecord *model) {
    s16 settle_frames;
    s16 move_frames_left;
    s32 heading_or_coord;
    u16 start_frames_left;
    u16 settle_frames_left;
    u16 anim_flags;
    u8 action_state;
    ActorRecord *attachment;
    s32 *move_state;

    action_state = actor->action_phase;
    switch (action_state) {
    case 0:
        if (sprite->flags & 0xE000) {
            if (*(u8 * *)&sprite->frameTable != player_push_loop_frames) {
                sprite->frameTable = player_push_loop_frames;
                set_sprite_animation_frame(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + model->facing + 0x100)
                    >> 9) & 7) + player_push_loop_frames), 0, 1);
                return;
            }
        } else {
            heading_or_coord = resolve_player_input_facing((actor->unk_9E), ((void *)actor) + 0xA2, ((void *)model) + 0x2A) << 0x10;
            if ((heading_or_coord >> 0x10) == 0xFFF) {
                return;
            }
            if (((model->facing >> 9) & 7) == ((heading_or_coord >> 0x19) & 7)) {
                return;
            }
            if ((has_action_input_without_modifier(heading_or_coord) << 0x10) == 0) {
                return;
            }
        }
        actor->unk_8C.handler = handle_player_input;
        return;
    case 16:
        ((ObjectPosition *)motion)->velocity_x.w.i = dir_step_x[(model->facing >> 9) & 7] * 8;
        ((ObjectPosition *)motion)->velocity_y.w.i = dir_step_y[(model->facing >> 9) & 7] * 8;
        start_frames_left = actor->action_timer - 1;
        actor->action_timer = start_frames_left;
        if ((start_frames_left << 0x10) > 0) {
            return;
        }
        sprite->frameTable = player_push_frames;
        set_sprite_animation_frame(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + model->facing + 0x100) >> 9) & 7)
            + player_push_frames), 0, 1);
        attachment = ((PlayerRecord *)actor)->unk_124;
        attachment->flags1C = (attachment->flags1C | 0x100);
        ((ActorRecord *)(((PlayerRecord *)actor)->unk_124))->movement_facing = model->facing;
        ((ActorRecord *)(((PlayerRecord *)actor)->unk_124))->target = model;
        actor->action_phase = (u8) (actor->action_phase + 1);
        return;
    case 17:
        if (sprite->flags & 0xE000) {
            sprite->frameTable = player_push_move_direction_frames;
            set_sprite_animation_frame(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + model->facing + 0x100)
                >> 9) & 7) + player_push_move_direction_frames), 0, 1);
            actor->action_phase = (u8) (actor->action_phase + 1);
        }
    case 18:
        move_state = &g_dungeon_status.turn_scale;
        if (((DungeonGlobalStatus *)move_state)->movement_frames_left != 0) {
            heading_or_coord = ((ObjectPosition *)motion)->x.w.i;
            {
                s32 delta;
                s32 direction_offset;
                delta = sprite->tile_x << 6;
                direction_offset = dir_step_x[(model->facing >> 9) & 7] * 0x10;
                direction_offset += 0x20;
                delta += direction_offset;
                delta -= heading_or_coord;
                ((ObjectPosition *)motion)->velocity_x.v = (s32) ((delta
                    << 0x10) / (s16) ((DungeonGlobalStatus *)move_state)->movement_frames_left);
            }
            heading_or_coord = ((ObjectPosition *)motion)->y.w.i;
            {
                s32 delta;
                s32 direction_offset;
                delta = sprite->tile_y << 6;
                direction_offset = dir_step_y[(model->facing >> 9) & 7] * 0x10;
                direction_offset += 0x20;
                delta += direction_offset;
                delta -= heading_or_coord;
                ((ObjectPosition *)motion)->velocity_y.v = (s32) ((delta
                    << 0x10) / ((struct D83460_VIEW *) move_state)->divisor[-1]);
            }
        }
        if (!((u16) ((DungeonGlobalStatus *)move_state)->movement_frames_left & 3)) {
            spawn_opposite_offset_effect(motion, model->facing);
        }
        move_frames_left = (u16) ((DungeonGlobalStatus *)move_state)->movement_frames_left - 1;
        ((DungeonGlobalStatus *)move_state)->movement_frames_left = move_frames_left;
        if ((move_frames_left << 0x10) > 0) {
            return;
        }
        ((DungeonGlobalStatus *)move_state)->movement_frames_left = 0;
        ((ObjectPosition *)motion)->velocity_z.v = 0;
        ((ObjectPosition *)motion)->velocity_y.v = 0;
        ((ObjectPosition *)motion)->velocity_x.v = 0;
        sprite->frameTable = player_push_loop_frames;
        set_sprite_animation_frame(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + model->facing + 0x100) >> 9) & 7)
            + player_push_loop_frames), 0, 1);
        actor->action_timer = 2U;
        actor->action_phase = 0x13U;
        return;
    case 19:
        settle_frames = actor->action_timer;
        if (settle_frames != 0) {
            {
                s32 delta;
                s32 origin;
                delta = sprite->tile_x << 6;
                origin = ((ObjectPosition *)motion)->x.w.i;
                origin -= 0x20;
                delta -= origin;
                ((ObjectPosition *)motion)->velocity_x.v = (s32) ((delta << 0x10) / settle_frames);
            }
            {
                s32 delta;
                s32 origin;
                origin = ((ObjectPosition *)motion)->y.w.i;
                origin -= 0x20;
                delta = sprite->tile_y << 6;
                delta -= origin;
                ((ObjectPosition *)motion)->velocity_y.v = (s32) ((delta
                    << 0x10) / actor->action_timer);
            }
            if (actor->action_timer != 0) {
                settle_frames_left = actor->action_timer - 1;
                actor->action_timer = settle_frames_left;
                if ((settle_frames_left << 0x10) == 0) {
                    ((ObjectPosition *)motion)->velocity_y.v = 0;
                    ((ObjectPosition *)motion)->velocity_x.v = 0;
                }
            }
        }
        anim_flags = sprite->flags;
        if (!(anim_flags & 0x8000)) {
            if (!(anim_flags & 0x6000)) {
                return;
            }
            if (actor->action_timer != 0) {
                return;
            }
        }
        ((ObjectPosition *)motion)->velocity_z.v = 0;
        ((ObjectPosition *)motion)->velocity_y.v = 0;
        ((ObjectPosition *)motion)->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        process_unflagged_linked_entries_alt(model->next_actor_header);
        process_unflagged_linked_entries(model->next_actor_header);
        {
            DungeonGlobalStatus *action_status = &g_dungeon_status;
            u16 action_flags;
            action_flags = action_status->flags;
            action_flags = (u16) (action_flags | 0x812);
            action_status->flags = action_flags;
        }
        actor->unk_8C.handler = handle_player_input;
        return;
    default:
        return;
    }
}
