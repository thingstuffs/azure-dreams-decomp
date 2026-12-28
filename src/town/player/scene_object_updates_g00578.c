/* Initialize and update enabled player scene objects. */
#include "town/player/scene_object_updates_g00578.h"
#include "town/player/state_fields.h"
#include "town/player/effect.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/person/position.h"
#include "town/player.h"
#include "town/person.h"
#include "town/event/object.h"
#include "town/event/state.h"
#include "town.h"
#include "shared/direction.h"

/* Creates and initializes the enabled town object using its saved or default position. */
void create_owned_bicycle(void) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TownObjectRecord *state;
    s32 *saved_position;
    void *object_resource;
    s32 *default_position;
    s32 coordinate;
    s32 default_z;

    if (test_resident_bitmap_bit(F_get_bike) != 0) {
        if (test_resident_bitmap_bit(F_get_bike_b) != 0) {
            bicycle_update_entries = bicycle_fast_update_entries;
            bicycle_start_entries[0] = bicycle_fast_start_entries;
            town_movement_speed = 0x260000;
        } else {
            bicycle_update_entries = bicycle_slow_update_entries;
            bicycle_start_entries[0] = bicycle_slow_start_entries;
            town_movement_speed = 0x1C0000;
        }
        object = create_town_effect_object(&scene_object_list_anchor, 0, update_entity_sprite_and_effects, 0);
        if (object != NULL) {
            position = object->position;
            object_resource = object->sprite;
            saved_position = bike_saved_position;
            position->x.v = bike_saved_position[0];
            state = NODE_BODY(object);
            position->y.v = saved_position[1];
            position->z.v = saved_position[2];
            position->z.w.i = query_ground_height(position);

            if (position->z.v < WORLD_UNITS(-48) || position->z.v > WORLD_UNITS(16)) {
                default_position = bike_default_position;
                coordinate = default_position[0];
                bike_saved_position[0] = coordinate;
                position->x.v = coordinate;
                coordinate = default_position[1];
                saved_position[1] = coordinate;
                position->y.v = coordinate;
                default_z = default_position[2];
                saved_position[2] = default_z;
                position->z.v = default_z;
            }

            state->tail.bicycle.previous_y = state->tail.bicycle.older_y = position->y.v;
            init_scene_list_node(&state->collider.head, position, &bicycle_collision_bounds);
            initialize_optional_object_state(state, position, object_resource, bicycle_object_state_handlers);
            set_direction_animations(state, object_resource, bicycle_update_entries_read_alias);
            NODE_HEADER(state)->update_callback = update_entity_sprite_and_effects;
            set_flagged_entry_values(bicycle_flagged_entry_lists, 0);
        }
    }
}

/* Update the bicycle's sprite, and flash it white with an effect whenever it crosses Y 0x650. */
void update_entity_sprite_and_effects(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectPosition effect_pos;
    s32 frame_index;

    entity->state_callback(entity, entity, position, sprite);
    if (!(NODE_HEADER(entity)->flags & NODE_REMOVE)) {
        set_collider_flags_from_hit_sides(clamp_xy_and_stop_blocked_motion(position), entity);

        frame_index = quantize_heading_to_sector(entity->heading, entity->direction_count);
        if (entity->direction_index != frame_index) {
            select_record_entry_and_value(sprite, entity->direction_animations[frame_index], sprite->frame_index);
            entity->direction_index = frame_index;
        }

        if (check_heading_needs_sprite_flip(entity->heading, entity->direction_count) != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
                   /* The sprite flags are stored before the next call is set up, to match the original. */
        advance_sprite_animation_and_textures(sprite);

        if (position->y.v <= WORLD_UNITS(0x650) && entity->tail.bicycle.previous_y > 0x06500000) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xFF;
            effect_pos.x.v = position->x.v;
            effect_pos.y.v = WORLD_UNITS(0x640);
            effect_pos.z.v = position->z.v - 0x00280000;
            create_colored_scaled_effect(&effect_pos);
        } else if (position->y.v > WORLD_UNITS(0x650) && entity->tail.bicycle.previous_y <= 0x06500000 &&
            entity->tail.bicycle.older_y <= 0x06500000) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xFF;
            effect_pos.x.v = position->x.v;
            effect_pos.y.v = WORLD_UNITS(0x660);
            effect_pos.z.v = position->z.v - 0x00280000;
            create_shrinking_white_fade_effect(&effect_pos);
        } else {
            sprite->color.c.r -= 8;
            if ((u32)(sprite->color.c.r & 0xFF) < COLOR_NEUTRAL_LEVEL) {
                sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
            }
            sprite->color.c.g -= 0x10;
            if ((u32)(sprite->color.c.g & 0xFF) < COLOR_NEUTRAL_LEVEL) {
                sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
            }
            sprite->color.c.b = sprite->color.c.g;
        }
        entity->tail.bicycle.older_y = entity->tail.bicycle.previous_y;
        entity->tail.bicycle.previous_y = position->y.v;
    }
}

/* Initialize object state and position, then invoke its new callback. */
void start_bicycle_at_view_reference(TownObjectRecord *object, TownObjectRecord *state, ObjectPosition *motion, SpriteFrameState *sprite)
{
    void **entries;

    state->collider.head.active = 0;
    entries = bicycle_start_entries[0];
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
    object->state_callback = update_bicycle_position_and_heading;
    set_direction_animations(object, sprite, entries);
    start_player_bicycle_ride();
    motion->x.v = view_reference_entity.x.v;
    motion->y.v = view_reference_entity.y.v;
    motion->z.v = view_reference_entity.z.v;
    set_player_sprite_group_callback(0xE5, take_pending_sprite_command);
    set_flagged_entry_values(bicycle_flagged_entry_lists, store_pending_value_and_get_source);
    update_bicycle_position_and_heading(object, state, motion, sprite);
}

/* Saves the bicycle's position and rounds its heading. While the scene anchor runs update_player_on_bicycle,
 * it takes the view's position and the player's display_facing instead. */
void update_bicycle_position_and_heading(TownObjectRecord *object, TownObjectRecord *update_context, ObjectPosition *position, SpriteFrameState *sprite) {
    u32 heading;
    ObjectNodeHeader *state;
    s32 *saved_position;
    ObjectPosition *fixed_position;

    state = &scene_object_list_anchor;
    if (state->update_callback != update_player_on_bicycle) {
        set_flagged_entry_values(bicycle_flagged_entry_lists, 0);
        *bike_saved_position = position->x.v;
        saved_position = bike_saved_position;
        saved_position[1] = position->y.v;
        saved_position[2] = position->z.v;
        set_direction_animations(object, sprite, bicycle_update_entries);
        set_actor_motion_and_height_sprite(object, update_context, position, sprite);
        heading = (u16)object->heading;
        heading += ANGLE_STEP;
        heading &= 0xFC00;
    } else {
        TownPlayerRecord *player = NODE_BODY(state);

        fixed_position = &view_reference_entity;
        position->x.v = view_reference_entity.x.v;
        position->y.v = fixed_position->y.v;
        position->z.v = fixed_position->z.v;
        heading = (u16)player->display_facing;
    }
    object->heading = heading;
}
