/* Initialize object resources. */
#include "shared/town_person_ids.h"
#include "town/person/object/initialize_object_resources_g01178.h"
#include "shared/object_node.h"
#include "town/person/object.h"
#include "town/map/object.h"
#include "engine/script.h"
#include "town/person/person_object_lifecycle_g00659.h"
#include "town/person/position_callbacks_api.h"
#include "town/map.h"

/* Initialize object resources and display state, then copy its position to shared state. */
void initialize_camera_chase_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *display_state) {
    ObjectPosition *shared_position;

    register_object_slot_with_tables(object, TOWN_PERSON_ANGEL, camera_chase_state_handlers, camera_chase_script_action_handlers,
                  camera_chase_animation_lists, &camera_chase_descriptor);
    position->z.v = WORLD_UNITS(-128);
    object->descriptor->entries[1] = camera_chase_heading_entries;
    NODE_HEADER(object)->update_callback = &set_camera_chase_data;
    display_state->tpage_abr = 0;
    display_state->flags = display_state->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    create_gray_sprite_user_object(NODE_HEADER(object));
    create_resource_display_object(0);
    create_resource_display_object(1);
    display_state->scale_x = display_state->scale_y = ONE / 2;
    position->y.v = WORLD_UNITS(0x430);
    view_reference_entity.x.v = position->x.v;
    shared_position = &view_reference_entity;
    shared_position->y.v = position->y.v;
    shared_position->z.v = position->z.v;
    copy_object_position_and_velocity(&town_position_reference_state, shared_position);
}

/* Set camera chase data and the object handler when the request succeeds. */
void set_camera_chase_data(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    ObjectPosition *chase_fix;
    s32 second_value;

    if (service_script_controller() != 0) {
        camera_chase_override_target.x.v = position->x.v;
        second_value = position->y.v;
        chase_fix = &camera_chase_override_target;
        chase_fix->z.v = 0;
        chase_fix->y.v = second_value;
        tcame_chase_fix(chase_fix);
        NODE_HEADER(object)->update_callback = update_object_motion_and_flags;
    }
}

/*
 * Clears the object-index slot selected by the word at offset 0x60, then runs
 * apply_object_setup_and_update.
 */
void clear_slot_flag_and_update(TownObjectRecord *obj, struct ObjectPosition *position, struct SpriteFrameState *sprite)
{
    object_index_slots[obj->slot].motion_id = 0;
    apply_object_setup_and_update(obj, position, sprite);
}

/* Updates and clamps record motion, delegating when the lower bound is reached. */
void accelerate_to_lower_limit(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    if (motion->z.v == WORLD_UNITS(-0x800)) {
        apply_object_setup_and_update(object, motion, sprite);
        return;
    }

    motion->velocity_y.v += WORLD_UNITS(-2);
    motion->velocity_z.v -= WORLD_UNITS(1) / 2;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    if (motion->velocity_y.v <= (s32)0xFF000000) {
        motion->velocity_y.v = WORLD_UNITS(-0x100);
    }
    if (motion->velocity_z.v <= (s32)0xFF000000) {
        motion->velocity_z.v = WORLD_UNITS(-0x100);
    }
    if (motion->y.v <= (s32)0xF8000000) {
        motion->y.v = WORLD_UNITS(-0x800);
    }
    if (motion->z.v <= (s32)0xF8000000) {
        motion->z.v = WORLD_UNITS(-0x800);
    }
}

/* Clear the actor table flag, install its handler, and initialize state values. */
void init_actor_handler_state(struct TownObjectRecord *actor, ObjectPosition *motion) {
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = accelerate_to_lower_limit;
    motion->velocity_y.v = WORLD_UNITS(8);
    motion->velocity_z.v = WORLD_UNITS(4);
}

/* Allocates an object and initializes its display part and user data. */
void *create_gray_sprite_user_object(ObjectNodeHeader *owner)
{
    SpriteFrameState *part;
    ObjectNodeHeader *object;
    GraySpriteUserBody *body;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object == NULL) {
        return NULL;
    }

    {
        void *return_object;
        u16 flags;

        object->update_callback = place_at_owner_sprite_offset;
        body = NODE_BODY(object);
        body->owner = owner;
        part = object->sprite;
        part->scale_x = part->scale_y = ONE * 3 / 2;
        part->color.c.r = part->color.c.g = part->color.c.b = 0x4C;
        part->source = dimmed_sprite_source;
        part->frame_entry = 0;
        part->frame_index = 0;
        part->frame_ticks = 0;
        part->depth_bias = -0x10;
        register_node(object, draw_sprites_with_dimmed_copies);
        return_object = object;
        flags = part->flags;
        part->tpage_abr = BLEND_ADD;
        part->flags = flags | (SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        return return_object;
    }
}
