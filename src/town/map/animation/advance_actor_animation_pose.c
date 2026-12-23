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


/* Advances the actor animation state and applies a timed pose offset. */
void advance_actor_animation_pose(TownObjectRecord *actor, ObjectPosition *pose, SpriteFrameState *animation) {
    YorozuPoseSources animations;
    s16 animation_index;
    s16 elapsed_frames;

    animations = yorozu_pose_sprite_sources;
    advance_sprite_animation_and_textures(animation);
    switch (actor->phase) {
    case 0:
        if ((service_script_controller() != 0) && (check_town_target_and_callback(actor) != 0)) {
            animation_index = rand() & 7;
            actor->phase = animation_index;
            actor->tail.pose_prop.animation_index = animation_index;
            select_record_entry_and_value(animation, animations.entries[actor->phase], 0);
            actor->phase += 0x20;
        }
        break;
    case 0x20:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        select_record_entry_and_value(animation, animations.entries[0], 0);
        actor->timer = 0;
        actor->tail.pose_prop.animation_index = 0;
        pose->z.w.i = actor->tail.pose_prop.base_height;
        actor->phase = 0x60;
        break;
    case 0x23:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        actor->timer = 6;
        actor->tail.pose_prop.animation_index = 8;
        select_record_entry_and_value(animation, animations.entries[8], 0);
        actor->phase = 0x40;
        break;
    case 0x24:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        select_record_entry_and_value(animation, yorozu_pose_return_sprite_source, 0);
        actor->phase = 0x20;
        break;
    case 0x25:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        select_record_entry_and_value(animation, yorozu_pose_return_sprite_source, 0);
        actor->phase = 0x20;
        break;
    case 0x21:
    case 0x22:
    case 0x26:
    case 0x27:
        if (!(animation->flags & SPRITE_ANIM_DONE))
            return;
        actor->phase = 0x60;
        break;
    case 0x40:
        pose->z.w.i = actor->tail.pose_prop.base_height + (rcos((actor->timer << 0xC) / 22) >> 8);
        elapsed_frames = actor->timer++;
        if (elapsed_frames >= 0xDC) {
            actor->phase = 0x20;
        }
        break;
    case 0x60:
        if ((service_script_controller() == 0) || (check_town_target_and_callback(actor) == 0)) {
            actor->phase = 0;
        }
        break;
    }

    if (animation->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(animation, animations.entries[actor->tail.pose_prop.animation_index], 0);
    }
}
