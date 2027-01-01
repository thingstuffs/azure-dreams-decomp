/* Set up the angel and its follower, fix the camera target and control flight along Y and Z. */
#include "shared/town_person_ids.h"
#include "town/person/angel/flight_and_camera.h"
#include "shared/object_node.h"
#include "town/person/object.h"
#include "town/map/object.h"
#include "engine/script.h"
#include "town/person/person_object_lifecycle.h"
#include "town/person/position_callbacks_api.h"
#include "town/map.h"
#include "town/menu/motion.h"

/* Set up the translucent half-size angel with a gray follower and two animated strips. Copy its position to the view
 * and town position references. */
void init_angel_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectPosition *shared_position;

    register_object_slot_with_tables(object, TOWN_PERSON_ANGEL, camera_chase_state_handlers,
                                     camera_chase_script_action_handlers, camera_chase_animation_lists,
                                     &camera_chase_descriptor);
    position->z.v = WORLD_UNITS(-128);
    object->descriptor->entries[1] = camera_chase_heading_entries;
    NODE_HEADER(object)->update_callback = &set_camera_chase_data;
    sprite->tpage_abr = 0;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    create_gray_sprite_following_owner(NODE_HEADER(object));
    create_animated_strip_display(STRIP_WAVE_ADD);
    create_animated_strip_display(STRIP_WAVE_SUBTRACT);
    sprite->scale_x = sprite->scale_y = ONE / 2;
    position->y.v = WORLD_UNITS(1072);
    view_reference_entity.x.v = position->x.v;
    shared_position = &view_reference_entity;
    shared_position->y.v = position->y.v;
    shared_position->z.v = position->z.v;
    copy_object_position_and_velocity(&town_position_reference_state, shared_position);
}

/* Once a script or map change is pending, fixes the camera chase on the object's X and Y at Z 0 and changes the
 * object's update. */
void set_camera_chase_data(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    ObjectPosition *chase_fix;
    s32 target_y;

    if (is_runtime_script_or_map_change_pending() != 0) {
        camera_chase_override_target.x.v = position->x.v;
        target_y = position->y.v;
        chase_fix = &camera_chase_override_target;
        chase_fix->z.v = 0;
        chase_fix->y.v = target_y;
        tcame_chase_fix(chase_fix);
        NODE_HEADER(object)->update_callback = update_person_state_and_facing_sprite;
    }
}

/* Clears the motion ID of the person's slot, then runs reset_person_animation_and_script_handler. */
void clear_slot_flag_and_update(TownObjectRecord *obj, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite) {
    object_index_slots[obj->slot].motion_id = 0;
    reset_person_animation_and_script_handler(obj, position, sprite);
}

/* Accelerates the person toward lower Y and upward; on the update after Z reaches -2048, runs
 * reset_person_animation_and_script_handler instead. */
void accelerate_to_lower_limit(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    if (position->z.v == WORLD_UNITS(-2048)) {
        reset_person_animation_and_script_handler(object, position, sprite);
        return;
    }

    position->velocity_y.v += WORLD_UNITS(-2);
    position->velocity_z.v -= WORLD_UNITS(1) / 2;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    if (position->velocity_y.v <= (s32)0xFF000000) {
        position->velocity_y.v = WORLD_UNITS(-256);
    }
    if (position->velocity_z.v <= (s32)0xFF000000) {
        position->velocity_z.v = WORLD_UNITS(-256);
    }
    if (position->y.v <= (s32)0xF8000000) {
        position->y.v = WORLD_UNITS(-2048);
    }
    if (position->z.v <= (s32)0xF8000000) {
        position->z.v = WORLD_UNITS(-2048);
    }
}

/* Clear the motion ID, set the starting Y and Z speeds and let accelerate_to_lower_limit fly the person from there. */
void init_actor_handler_state(struct TownObjectRecord *actor, ObjectPosition *motion) {
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = accelerate_to_lower_limit;
    motion->velocity_y.v = WORLD_UNITS(8);
    motion->velocity_z.v = WORLD_UNITS(4);
}

/* Create a translucent gray sprite that follows its owner. Return the new node or null. */
ObjectNodeHeader *create_gray_sprite_following_owner(ObjectNodeHeader *owner) {
    SpriteFrameState *part;
    ObjectNodeHeader *object;
    GraySpriteUserBody *body;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object == NULL) {
        return NULL;
    }

    object->update_callback = place_at_owner_sprite_offset;
    body = NODE_BODY(object);
    body->owner = owner;
    part = object->sprite;
    part->scale_x = part->scale_y = ONE * 3 / 2;
    part->color.c.r = part->color.c.g = part->color.c.b = 0x4C;
    part->source = dimmed_sprite_source;
    part->frame_entry = NULL;
    part->frame_index = 0;
    part->frame_ticks = 0;
    part->depth_bias = -16;
    register_node(object, draw_sprites_with_dimmed_copies);
    part->tpage_abr = BLEND_ADD;
    part->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    return object;
}
