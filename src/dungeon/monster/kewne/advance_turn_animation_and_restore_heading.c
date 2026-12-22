#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "engine/graphics.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"






/* Advances an actor's turn-and-animation sequence and restores its saved heading. */
void advance_turn_animation_and_restore_heading(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor) {
    ActorRecord *transform = actor;
    s32 heading;
    GameWork *scene_state = &g_game_work;
    u8 *frame_2;
    u8 *animation_table_2;

    switch (body->action_phase) {
    case 0:
        heading = transform->facing & 0xFFF;
        transform->facing = heading;
        if (((0x400 - ((((u16)scene_state->view.camera_rotation.parts.viewAngle) + 0x100) & 0xE00)) & 0xE00) != heading) {
            transform->facing = heading + 0x200;
            return;
        }
        body->action_phase++;
        return;
    case 1:
        if (body->height_offset.parts.high == 0) {
            u8 *frame;
            u8 *animation_table = kewne_frame_set_4;
            animation->frameTable = animation_table;
            frame = ((unsigned long)VIEW_DIRECTION(transform->facing)) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        if ((animation->flags & SPRITE_OFFSCREEN) == 0) {
            return;
        }
        animation_table_2 = kewne_frame_set_4;
        animation->frameTable = animation_table_2;
        frame_2 = ((unsigned long)VIEW_DIRECTION(transform->facing)) + animation_table_2;
        select_sprite_entry(animation, *frame_2, 0);
        body->action_phase++;
        return;
    case 2:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *frame;
            u8 *animation_table;
            animation_table = kewne_turn_hold_frames;
            animation->frameTable = animation_table;
            frame = ((unsigned long)VIEW_DIRECTION(transform->facing)) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        return;
    case 3:
        if (((u16)scene_state->buttons) != 0) {
            u8 *frame;
            u8 *animation_table = kewne_frame_set_4;
            animation->frameTable = animation_table;
            frame = ((unsigned long)VIEW_DIRECTION(transform->facing)) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_IDLE_POSE) {
            u8 *frame;
            u8 *animation_table = kewne_frame_set_4;
            animation->frameTable = animation_table;
            frame = ((unsigned long)VIEW_DIRECTION(transform->facing)) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        return;
        body->action_phase++;
        return;
    case 4:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *animation_table;

            transform->flags1C |= ACTOR_HOVERING;
            animation_table = kewne_turn_frames;
            animation->frameTable = animation_table;
            select_sprite_entry(animation, animation_table[VIEW_DIRECTION(transform->facing)], 0);
            body->action_callback.handler = kewne_action_resume_address;
            transform->facing = body->tail.scratch.kewne.saved_facing;
            body->tail.scratch.kewne.charge_ticks = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        return;
    default:
        return;
    }
}
