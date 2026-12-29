/* Create positioned sprite object. */
#include "engine/graphics/sprite_animation.h"
#include "town/menu/object/create_positioned_sprite_object_g01142.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/person/position.h"
#include "town/player.h"
#include "engine/node.h"
#include "town/menu/object.h"

/* Launch the emote 36 units above the supplied position with two bounces before its landing callback. */
ObjectNodeHeader *create_emote_sprite_object(ObjectPosition *position, EmoteObjectCallback on_ground, SpriteSourceEntry *sprite_entries) {
    ObjectNodeHeader *object;
    TownObjectRecord *object_state;
    ObjectPosition *transform;
    SpriteFrameState *sprite;

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    object_state = NODE_BODY(object);
    transform = object->position;
    sprite = object->sprite;
    transform->x.v = position->x.v;
    transform->y.v = position->y.v;
    {
        s32 *height = &transform->z.v;

        *height = position->z.v + (-0x240000);
    }
    transform->velocity_x.v = emote_initial_xy_velocity[0];
    transform->velocity_y.v = emote_initial_xy_velocity[1];
    object->update_callback = &invoke_emote_object_callback;
    object_state->handler = on_ground;
    object_state->work_90 = 2;
    load_emote_launch_velocity(object_state, transform, sprite);
    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.word = COLOR_NEUTRAL;
    select_record_entry_and_value(sprite, sprite_entries, 0);
    register_node_if_unregistered(object_state, project_sprite_chain);
    return object;
}

/* Use the remaining bounce count to select the Z launch velocity, then switch to rising motion. */
void load_emote_launch_velocity(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *unused_sprite) {
    motion->velocity_z.v = emote_launch_z_velocities[object->work_90];
    object->state_callback = &advance_emote_motion;
}

/* Invoke the object's callback. */
void invoke_emote_object_callback(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    EmoteObjectCallback callback = object->state_callback;

    callback(object, motion, sprite);
}

/* Move the emote with gravity and switch to the ground contact handler when it stops rising. */
void advance_emote_motion(TownObjectRecord *object, ObjectPosition *motion, struct SpriteFrameState *unused_sprite) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    add_vertical_gravity(motion);
    if (motion->velocity_z.v >= 0) {
        object->state_callback = &advance_position_and_handle_ground_contact;
    }
}

/* Moves a falling emote; each landing launches it again until its count runs out, then it is hidden and its handler
 * is called. */
void advance_position_and_handle_ground_contact(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 x;
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    EmoteObjectCallback callback;

    x = motion->x.v;
    velocity_x = motion->velocity_x.v;
    velocity_y = motion->velocity_y.v;
    velocity_z = motion->velocity_z.v;
    x += velocity_x;
    motion->x.v = x;
    motion->y.v += velocity_y;
    motion->z.v += velocity_z;
    if (query_ground_height(motion) < motion->z.w.i) {
        motion->z.w.i = query_ground_height(motion);
        object->work_90--;
        if (object->work_90 < 0) {
            unlink_node_if_registered(object);
            callback = object->handler;
            callback(object, motion, sprite);
            return;
        }
        load_emote_launch_velocity(object, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
