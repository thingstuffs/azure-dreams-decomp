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

/* Runs Kewne's part of the idle pose: turns Kewne to a set angle to the view and holds until a button is pressed or
 * the player leaves the pose, then restores Kewne's facing. */
void advance_turn_animation_and_restore_heading(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor) {
    ActorRecord *actor_alias = actor;
    s32 heading;
    GameWork *scene_state = &g_game_work;
    u8 *frame_2;
    u8 *animation_table_2;

    switch (body->action_phase) {
    case KEWNE_IDLE_POSE_TURN:
        heading = actor_alias->creature.facing & ANGLE_MASK;
        actor_alias->creature.facing = heading;
        if (((ANGLE_QUARTER_TURN - (((u16)scene_state->view.camera_rotation.parts.viewAngle + ANGLE_STEP / 2) & ANGLE_OCTANT_MASK)) & ANGLE_OCTANT_MASK) != heading) {
            actor_alias->creature.facing = heading + ANGLE_STEP;
            return;
        }
        body->action_phase++;
        return;
    case KEWNE_IDLE_POSE_LAND:
        if (body->height_offset.parts.high == 0) {
            u8 *frame;
            u8 *animation_table = kewne_idle_pose_direction_frames;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(actor_alias->creature.facing) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        if ((animation->flags & SPRITE_OFFSCREEN) == 0) {
            return;
        }
        animation_table_2 = kewne_idle_pose_direction_frames;
        animation->frameTable = animation_table_2;
        frame_2 = VIEW_DIRECTION(actor_alias->creature.facing) + animation_table_2;
        select_sprite_entry(animation, *frame_2, 0);
        body->action_phase++;
        return;
    case KEWNE_IDLE_POSE_ENTER:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *frame;
            u8 *animation_table;
            animation_table = kewne_turn_hold_frames;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(actor_alias->creature.facing) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        return;
    case KEWNE_IDLE_POSE_HOLD:
        if ((u16)scene_state->controller.held != 0) {
            u8 *frame;
            u8 *animation_table = kewne_idle_pose_direction_frames;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(actor_alias->creature.facing) + animation_table;
            select_sprite_entry(animation, *frame, 0);
            body->action_phase++;
            return;
        }
        if (dungeon_player_actor->actor.action_id != PLAYER_STATE_IDLE_POSE) {
            u8 *frame;
            u8 *animation_table = kewne_idle_pose_direction_frames;
            animation->frameTable = animation_table;
            frame = VIEW_DIRECTION(actor_alias->creature.facing) + animation_table;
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

            actor_alias->creature.state_flags |= ACTOR_HOVERING;
            animation_table = kewne_turn_frames;
            SELECT_VIEW_FRAMES(animation, animation_table, actor_alias->creature.facing);
            body->action_callback.handler = dispatch_kewne_actions;
            actor_alias->creature.facing = body->tail.scratch.kewne.saved_facing;
            body->tail.scratch.kewne.idle_turn_ticks = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        return;
    default:
        return;
    }
}
