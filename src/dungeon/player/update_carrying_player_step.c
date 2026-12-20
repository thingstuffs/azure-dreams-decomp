#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/level.h"
#include "dungeon/player/item.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"


/* Updates timed movement and directional animation, then selects the next handler. */
void update_carrying_player_step(PlayerRecord *entity_in, ObjectPosition *motion_in, SpriteFrameState *sprite_in, PlayerRecord *actor_in) {
    PlayerRecord *entity = entity_in;
    ObjectPosition *motion = motion_in;
    SpriteFrameState *sprite = sprite_in;
    PlayerRecord *actor = actor_in;
    s32 vertical_speed;
    u8 phase;
    s32 start_y;
    s16 frames_left;
    u8 *anim_table;
    ActorActionHandler next_handler;

    phase = entity->actor.action_phase;
    switch (phase) {
    case 0:
    case 8:
    case 10:
        if (!(sprite->flags & 0x6000)) {
            return;
        }
        phase = entity->actor.action_phase;
        vertical_speed = 8;
        if (phase == 0) {
            vertical_speed = 0xFFF00000;
        } else {
            if (phase != vertical_speed) {
                vertical_speed = 0xFFEC0000;
            } else {
                vertical_speed = 0xFFF80000;
            }
        }
        motion->velocity_z.v = vertical_speed;
        if (actor->actor.flags1C & 0x100000) {
            anim_table = player_throw_frame_set;
        } else {
            anim_table = player_height_step_frames;
        }
        sprite->frameTable = anim_table;
        process_unflagged_linked_entries_alt(actor->actor.next_actor_header);
        process_unflagged_linked_entries(actor->actor.next_actor_header);
        g_dungeon_status.flags = (u16) (g_dungeon_status.flags | 0x812);
        entity->actor.action_state_flags = (u16) (entity->actor.action_state_flags & 0xFFF3);
        set_sprite_animation_frame(sprite, *(*(u8 **)((u8 *)sprite + 0x2C) + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->actor.facing + 0x100) >> 9) & 7)), 0, 1);
        entity->actor.action_phase = (u8) (entity->actor.action_phase + 1);
        return;
    case 1:
    case 9:
    case 11:
        if (g_dungeon_status.movement_frames_left != 0) {
            s32 target_x;
            s32 start_x;
            target_x = sprite->tile_x;
            target_x <<= 6;
            start_x = motion->x.w.i;
            start_x -= 0x20;
            motion->velocity_x.v = ((target_x - start_x) << 0x10) / (s16) g_dungeon_status.movement_frames_left;
            start_y = motion->y.w.i - 0x20;
            motion->velocity_y.v = (s32) ((s32) ((sprite->tile_y << 6) - start_y)
                << 0x10) / (s16) g_dungeon_status.movement_frames_left;
        }
        frames_left = (u16) g_dungeon_status.movement_frames_left - 1;
        g_dungeon_status.movement_frames_left = frames_left;
        if ((frames_left << 0x10) > 0) {
            return;
        }
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (actor->actor.flags1C & 0x100000) {
            if ((collect_ground_item(entity, motion, sprite, &actor->actor) << 0x10) <= 0) {
                return;
            }
            next_handler = handle_carrying_player_input;
            entity->actor.unk_8C.handler = next_handler;
            return;
        }
        if ((u8) entity->actor.action_phase < 0xAU) {
        if ((collect_ground_item(entity, motion, sprite, &actor->actor) << 0x10) <= 0) {
            return;
        }
        next_handler = handle_player_input;
        entity->actor.unk_8C.handler = next_handler;
        return;
        }
        sprite->frameTable = player_landing_frame_set;
        set_sprite_animation_frame(sprite, *(*(u8 **)((u8 *)sprite + 0x2C) + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->actor.facing + 0x100) >> 9) & 7)), 0, 1);
        g_dungeon_status.movement_frames_left = 1;
block_19:
        entity->actor.action_phase = (u8) (entity->actor.action_phase + 1);
        return;
    case 12:
        if (!(sprite->flags & 0x6000)) {
            return;
        }
        g_dungeon_status.movement_frames_left = 0;
block_22:
        if ((collect_ground_item(entity, motion, sprite, &actor->actor) << 0x10) <= 0) {
            return;
        }
        next_handler = handle_player_input;
block_24:
        entity->actor.unk_8C.handler = next_handler;
        return;
    }
}
