/* Initialize object resources.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800C7AB4.
 */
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

    register_object_slot_with_tables(object, 0x1D, &camera_chase_state_handlers, &camera_chase_script_action_handlers,
                  &camera_chase_animation_lists, &camera_chase_descriptor);
    position->z.v = 0xFF800000;
    object->descriptor->entries[1] = &camera_chase_heading_entries;
    NODE_HEADER(object)->update_callback = &set_camera_chase_data;
    display_state->tpage_abr = 0;
    display_state->flags = (u16) (display_state->flags | 0xC);
    create_gray_sprite_user_object(NODE_HEADER(object));
    create_resource_display_object(0);
    create_resource_display_object(1);
    display_state->scale_y = 0x800;
    display_state->scale_x = 0x800;
    position->y.v = 0x04300000;
    view_reference_entity.x.v = position->x.v;
    shared_position = &view_reference_entity;
    shared_position->y.v = (s32) position->y.v;
    shared_position->z.v = (s32) position->z.v;
    copy_object_position_and_velocity(&town_position_reference_state, shared_position);
}

/* Set camera chase data and the object handler when the request succeeds. */
void set_camera_chase_data(TownObjectRecord *object, ObjectPosition *chase_data, SpriteFrameState *request_param, s32 check_param) {
    IntVector3 *chase_fix;
    s32 second_value;

    if (service_script_controller() != 0) {
        camera_chase_override_target.x = chase_data->x.v;
        second_value = chase_data->y.v;
        chase_fix = &camera_chase_override_target;
        chase_fix->z = 0;
        chase_fix->y = second_value;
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
void accelerate_to_lower_limit(TownObjectRecord *context, ObjectPosition *record, SpriteFrameState *callback_arg) {
    if (record->z.v == -0x08000000) {
        apply_object_setup_and_update(context, record, callback_arg);
        return;
    }

    record->velocity_y.v += 0xFFFE0000;
    record->velocity_z.v -= 0x8000;
    record->y.v += record->velocity_y.v;
    record->z.v += record->velocity_z.v;

    if (record->velocity_y.v <= (s32)0xFF000000) {
        record->velocity_y.v = -0x01000000;
    }
    if (record->velocity_z.v <= (s32)0xFF000000) {
        record->velocity_z.v = -0x01000000;
    }
    if (record->y.v <= (s32)0xF8000000) {
        record->y.v = -0x08000000;
    }
    if (record->z.v <= (s32)0xF8000000) {
        record->z.v = -0x08000000;
    }
}

/* Clear the actor table flag, install its handler, and initialize state values. */
void init_actor_handler_state(struct TownObjectRecord *actor, ObjectPosition *state) {
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = D_800C5100;
    state->velocity_y.v = 0x80000;
    state->velocity_z.v = 0x40000;
}

/* Allocates an object and initializes its display part and user data. */
void *create_gray_sprite_user_object(ObjectNodeHeader *owner)
{
    SpriteFrameState *part;
    ObjectNodeHeader *object;
    GraySpriteUserBody *body;

    object = allocate_flagged_object_node(0x136);
    if (object == NULL) {
        return NULL;
    }

    {
        register void *return_object;
        register u16 flags;
        register s32 part_value;

        object->update_callback = place_at_owner_sprite_offset;
        body = NODE_BODY(object);
        body->owner = owner;
        part = object->sprite;
        part->scale_y = 0x1800;
        part->scale_x = 0x1800;
        part->color.c.b = 0x4C;
        part->color.c.g = 0x4C;
        part->color.c.r = 0x4C;
        part->source = dimmed_sprite_source;
        part->frame_entry = 0;
        part->frame_index = 0;
        part->frame_ticks = 0;
        part->depth_bias = -0x10;
        register_node(object, D_800345B8);
        return_object = object;
        flags = part->flags;
        part_value = 0x20;
        part->tpage_abr = part_value;
        part->flags = flags | 0x1C;
        return return_object;
    }
}
