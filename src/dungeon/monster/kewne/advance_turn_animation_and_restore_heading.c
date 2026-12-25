#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"






/* ActorRecord.action_phase of the pose that goes with PLAYER_STATE_IDLE_POSE. */
enum KewneIdlePosePhase {
    KEWNE_IDLE_POSE_TURN = 0, /* turn until it faces the camera */
    KEWNE_IDLE_POSE_LAND = 1, /* wait until it is on the ground */
    KEWNE_IDLE_POSE_ENTER = 2, /* wait for the end of the frames that lead to the pose */
    KEWNE_IDLE_POSE_HOLD = 3, /* hold the pose until a button is pressed or the pose of the player ends */
    KEWNE_IDLE_POSE_LEAVE = 4, /* wait for the end of the frames, then take back the facing */
};

/* Advances an actor's turn-and-animation sequence and restores its saved heading. */
void advance_turn_animation_and_restore_heading(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor) {
    ActorRecord *transform = actor;
    s32 heading;
    GameWork *scene_state = &g_game_work;
    u8 *frame_2;
    u8 *animation_table_2;

    switch (body->action_phase) {
    case KEWNE_IDLE_POSE_TURN:
        heading = transform->facing & ANGLE_MASK;
        transform->facing = heading;
        if (((ANGLE_QUARTER_TURN - (((u16)scene_state->view.camera_rotation.parts.viewAngle + ANGLE_STEP / 2) & 0xE00)) & 0xE00) != heading) {
            transform->facing = heading + ANGLE_STEP;
            return;
        }
        body->action_phase++;
        return;
    case KEWNE_IDLE_POSE_LAND:
        if (body->height_offset.parts.high == 0) {
            u8 *frame;
            u8 *animation_table = kewne_frame_set_4;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(transform->facing) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        if ((animation->flags & SPRITE_OFFSCREEN) == 0) {
            return;
        }
        animation_table_2 = kewne_frame_set_4;
        animation->frameTable = animation_table_2;
        frame_2 = VIEW_DIRECTION(transform->facing) + animation_table_2;
        select_sprite_entry(animation, *frame_2, 0);
        body->action_phase++;
        return;
    case KEWNE_IDLE_POSE_ENTER:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *frame;
            u8 *animation_table;
            animation_table = kewne_turn_hold_frames;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(transform->facing) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        return;
    case KEWNE_IDLE_POSE_HOLD:
        if ((u16)scene_state->buttons != 0) {
            u8 *frame;
            u8 *animation_table = kewne_frame_set_4;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(transform->facing) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_IDLE_POSE) {
            u8 *frame;
            u8 *animation_table = kewne_frame_set_4;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(transform->facing) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        return;
        body->action_phase++;
        return;
    case KEWNE_IDLE_POSE_LEAVE:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *animation_table;

            transform->flags1C |= ACTOR_HOVERING;
            animation_table = kewne_turn_frames;
            SELECT_VIEW_FRAMES(animation, animation_table, transform->facing);
            body->action_callback.handler = update_actor_animation_and_behavior;
            transform->facing = body->tail.scratch.kewne.saved_facing;
            body->tail.scratch.kewne.charge_ticks = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        return;
    default:
        return;
    }
}
