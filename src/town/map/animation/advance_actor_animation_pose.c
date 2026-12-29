#include "engine/graphics/sprite_animation.h"
#include "modules/town_map_props.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/dungeon_trail_views.h"

#include "shared/sprite_source.h"

#include "town/map/resource.h"
#include "town/map/animation.h"
#include "engine/script.h"


/* During a script or map change, choose one of eight animations at random when this actor is the player's active
 * interaction target. */
enum PosePropPhase {
    POSE_PROP_WAIT_TOUCH = 0,
    POSE_PROP_POSES = 0x20, /* the chosen animation is added; the first one, and the return to the first picture */
    POSE_PROP_POSE_1 = 0x21,
    POSE_PROP_POSE_2 = 0x22,
    POSE_PROP_POSE_3 = 0x23, /* goes on with BOB */
    POSE_PROP_POSE_4 = 0x24, /* goes back through another animation */
    POSE_PROP_POSE_5 = 0x25, /* as the one before */
    POSE_PROP_POSE_6 = 0x26,
    POSE_PROP_POSE_7 = 0x27,
    POSE_PROP_BOB = 0x40, /* up and down for 215 ticks */
    /* Wait until the script or map change is no longer pending or this actor is no longer the active interaction
     * target. */
    POSE_PROP_WAIT_LEAVE = 0x60,
};

/* Advances the actor animation state and applies a timed pose offset. */
void advance_actor_animation_pose(TownObjectRecord *actor, ObjectPosition *pose, SpriteFrameState *animation) {
    YorozuPoseSources animations;
    s16 animation_index;
    s16 elapsed_frames;

    animations = yorozu_pose_sprite_sources;
    advance_sprite_animation_and_textures(animation);
    switch (actor->phase) {
    case POSE_PROP_WAIT_TOUCH:
        if ((is_runtime_script_or_map_change_pending() != 0) && (check_town_target_and_callback(actor) != 0)) {
            animation_index = rand() & 7;
            actor->phase = animation_index;
            actor->tail.pose_prop.animation_index = animation_index;
            select_record_entry_and_value(animation, animations.entries[actor->phase], 0);
            actor->phase += POSE_PROP_POSES;
        }
        break;
    case POSE_PROP_POSES:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        select_record_entry_and_value(animation, animations.entries[0], 0);
        actor->timer = 0;
        actor->tail.pose_prop.animation_index = 0;
        pose->z.w.i = actor->tail.pose_prop.base_height;
        actor->phase = POSE_PROP_WAIT_LEAVE;
        break;
    case POSE_PROP_POSE_3:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        actor->timer = 6;
        actor->tail.pose_prop.animation_index = 8;
        select_record_entry_and_value(animation, animations.entries[8], 0);
        actor->phase = POSE_PROP_BOB;
        break;
    case POSE_PROP_POSE_4:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        select_record_entry_and_value(animation, yorozu_pose_return_sprite_source, 0);
        actor->phase = POSE_PROP_POSES;
        break;
    case POSE_PROP_POSE_5:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        select_record_entry_and_value(animation, yorozu_pose_return_sprite_source, 0);
        actor->phase = POSE_PROP_POSES;
        break;
    case POSE_PROP_POSE_1:
    case POSE_PROP_POSE_2:
    case POSE_PROP_POSE_6:
    case POSE_PROP_POSE_7:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        actor->phase = POSE_PROP_WAIT_LEAVE;
        break;
    case POSE_PROP_BOB:
        pose->z.w.i = actor->tail.pose_prop.base_height + (rcos((actor->timer << 0xC) / 22) >> 8);
        elapsed_frames = actor->timer++;
        if (elapsed_frames >= 0xDC) {
            actor->phase = POSE_PROP_POSES;
        }
        break;
    case POSE_PROP_WAIT_LEAVE:
        if ((is_runtime_script_or_map_change_pending() == 0) || (check_town_target_and_callback(actor) == 0)) {
            actor->phase = POSE_PROP_WAIT_TOUCH;
        }
        break;
    }

    if (animation->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(animation, animations.entries[actor->tail.pose_prop.animation_index], 0);
    }
}
