/* Create positioned sprite object.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800A9BA8.
 */
#include "engine/graphics/sprite_animation.h"
#include "town/menu/object/create_positioned_sprite_object_g01142.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/person/position.h"
#include "town/player.h"
#include "engine/node.h"
#include "town/menu/object.h"

/* Creates a positioned object and initializes its state and sprite. */
ObjectNodeHeader *create_emote_sprite_object(IntVector3 *position, EmoteObjectCallback on_ground, SpriteSourceEntry *graphic_id) {
    ObjectNodeHeader *object;
    TownObjectRecord *object_state;
    ObjectPosition *transform;
    SpriteFrameState *sprite;

    object = allocate_list_node(0x136, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    object_state = NODE_BODY(object);
    transform = object->position;
    sprite = object->sprite;
    transform->x.v = (s32) position->x;
    transform->y.v = (s32) position->y;
    {
        s32 *height = &transform->z.v;

        *height = (s32) (position->z + 0xFFDC0000);
    }
    transform->velocity_x.v = emote_initial_xy_velocity;
    transform->velocity_y.v = ((ObjectPosition *)(&emote_initial_xy_velocity))->y.v;
    object->update_callback = &invoke_emote_object_callback;
    object_state->handler = on_ground;
    object_state->unk_90 = 2;
    load_emote_launch_velocity(object_state, transform, sprite);
    sprite->scale_y = 0x1000;
    sprite->scale_x = 0x1000;
    sprite->color.word = 0x808080;
    select_record_entry_and_value(sprite, graphic_id, 0);
    register_node_if_unregistered(object_state, project_sprite_chain);
    return object;
}

/* Copy the indexed table value to the output and advance the object state. */
void load_emote_launch_velocity(TownObjectRecord *object, ObjectPosition *output, SpriteFrameState *unused) {
    output->velocity_z.v = emote_launch_z_velocities[object->unk_90];
    object->state_callback.as_pm = &D_800A7360;
}

/* Invoke the object's callback. */
void invoke_emote_object_callback(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    EmoteObjectCallback callback = object->state_callback.as_pm;

    callback(object, motion, sprite);
}

/* Accumulate motion offsets and switch the object handler when the final offset is nonnegative. */
void advance_emote_motion(TownObjectRecord *object, ObjectPosition *motion, struct SpriteFrameState *unused) {
    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32) (motion->z.v + (motion->velocity_z.v));
    add_vertical_gravity(motion);
    if (motion->velocity_z.v >= 0) {
        object->state_callback.as_pm = &advance_position_and_handle_ground_contact;
    }
}

/* Advances position and handles ground contact or continued motion. */
void advance_position_and_handle_ground_contact(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 x;
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    u16 counter;
    EmoteObjectCallback callback;

    x = motion->x.v;
    velocity_x = motion->velocity_x.v;
    velocity_y = motion->velocity_y.v;
    velocity_z = motion->velocity_z.v;
    x += velocity_x;
    motion->x.v = x;
    motion->y.v += velocity_y;
    motion->z.v += velocity_z;
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        counter = (u16)object->unk_90 - 1;
        object->unk_90 = counter;
        if ((s16)counter < 0) {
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
