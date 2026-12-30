/* The player's bicycle: created when owned, follows the rider's position and facing, and its position is saved on
 * dismount. */
#include "town/player/bicycle/bicycle_object_lifecycle.h"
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

#define ANGLE_QUARTER_TURN_ALIGN_MASK 0xFC00

/* bike_saved_position and bike_default_position share the same coordinate order. */
enum BikePositionIndex {
    BIKE_POSITION_X = 0, /* Read or store the bicycle's X coordinate in fixed point */
    BIKE_POSITION_Y = 1, /* Read or store the bicycle's Y coordinate in fixed point */
    BIKE_POSITION_Z = 2, /* Read or store the bicycle's Z coordinate in fixed point */
};

/* Creates the player's bicycle in town if it is owned, with the speed and frames of the booster if that is owned
 * too, at its saved place or, if the height there is out of range, at the default one. */
void create_owned_bicycle(void) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TownObjectRecord *bicycle;
    s32 *saved_position;
    SpriteFrameState *sprite;
    s32 *default_position;
    s32 coordinate;
    s32 default_z;

    if (test_resident_bitmap_bit(F_get_bike) != 0) {
        if (test_resident_bitmap_bit(F_get_bike_b) != 0) {
            bicycle_update_entries = bicycle_fast_update_entries;
            bicycle_start_entries[0] = bicycle_fast_start_entries;
            town_movement_speed = WORLD_UNITS(38);
        } else {
            bicycle_update_entries = bicycle_slow_update_entries;
            bicycle_start_entries[0] = bicycle_slow_start_entries;
            town_movement_speed = WORLD_UNITS(28);
        }
        object = create_town_effect_object(&scene_object_list_anchor, NULL, update_entity_sprite_and_effects, NULL);
        if (object != NULL) {
            position = object->position;
            sprite = object->sprite;
            saved_position = bike_saved_position;
            position->x.v = bike_saved_position[BIKE_POSITION_X];
            bicycle = NODE_BODY(object);
            position->y.v = saved_position[BIKE_POSITION_Y];
            position->z.v = saved_position[BIKE_POSITION_Z];
            position->z.w.i = query_ground_height(position);

            if (position->z.v < WORLD_UNITS(-48) || position->z.v > WORLD_UNITS(16)) {
                default_position = bike_default_position;
                coordinate = default_position[BIKE_POSITION_X];
                bike_saved_position[BIKE_POSITION_X] = coordinate;
                position->x.v = coordinate;
                coordinate = default_position[BIKE_POSITION_Y];
                saved_position[BIKE_POSITION_Y] = coordinate;
                position->y.v = coordinate;
                default_z = default_position[BIKE_POSITION_Z];
                saved_position[BIKE_POSITION_Z] = default_z;
                position->z.v = default_z;
            }

            bicycle->tail.bicycle.previous_y = bicycle->tail.bicycle.older_y = position->y.v;
            init_scene_list_node(&bicycle->collider.head, position, &bicycle_collision_bounds);
            init_optional_object_state(bicycle, position, sprite, bicycle_object_state_handlers);
            set_direction_animations(bicycle, sprite, bicycle_update_entries_read_alias);
            NODE_HEADER(bicycle)->update_callback = update_entity_sprite_and_effects;
            set_flagged_entry_values(bicycle_flagged_entry_lists, NULL);
        }
    }
}

/* Update the bicycle sprite and flash white with an effect on crossing to Y at or below 1616, or on crossing back
 * after two samples on that side. */
void update_entity_sprite_and_effects(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectPosition effect_pos;
    s32 direction_index;

    entity->state_callback(entity, entity, position, sprite);
    if (!(NODE_HEADER(entity)->flags & NODE_REMOVE)) {
        set_collider_flags_from_hit_sides(clamp_xy_and_stop_blocked_motion(position), entity);

        direction_index = quantize_heading_to_sector(entity->heading, entity->direction_count);
        if (entity->direction_index != direction_index) {
            select_record_entry_and_value(sprite, entity->direction_animations[direction_index].frames,
                                          sprite->frame_index);
            entity->direction_index = direction_index;
        }

        if (check_heading_needs_sprite_flip(entity->heading, entity->direction_count) != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
                   /* The sprite flags are stored before the next call is set up, to match the original. */
        advance_sprite_animation_and_textures(sprite);

        if (position->y.v <= WORLD_UNITS(1616) && entity->tail.bicycle.previous_y > WORLD_UNITS(1616)) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_CHANNEL_MAX;
            effect_pos.x.v = position->x.v;
            effect_pos.y.v = WORLD_UNITS(1600);
            effect_pos.z.v = position->z.v - WORLD_UNITS(40);
            create_colored_scaled_effect(&effect_pos);
        } else if (position->y.v > WORLD_UNITS(1616) && entity->tail.bicycle.previous_y <= WORLD_UNITS(1616) &&
                   entity->tail.bicycle.older_y <= WORLD_UNITS(1616)) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_CHANNEL_MAX;
            effect_pos.x.v = position->x.v;
            effect_pos.y.v = WORLD_UNITS(1632);
            effect_pos.z.v = position->z.v - WORLD_UNITS(40);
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

/* Disable the bicycle's collider, stop its motion and start the ride at the view reference position. Set up the
 * sprite callbacks and immediately update the bicycle's position and heading. */
void start_bicycle_at_view_reference(TownObjectRecord *object, TownObjectRecord *same_object, ObjectPosition *motion,
                                     SpriteFrameState *sprite) {
    TownAnimationSource *entries;

    same_object->collider.head.active = 0;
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
    set_player_sprite_group_callback(TOWN_ANIM_GROUP_BICYCLE, take_pending_sprite_command);
    set_flagged_entry_values(bicycle_flagged_entry_lists, store_pending_value_and_get_source);
    update_bicycle_position_and_heading(object, same_object, motion, sprite);
}

/* Saves the bicycle's position and rounds its heading. While the scene anchor runs update_player_on_bicycle,
 * it takes the view's position and the player's display_facing instead. */
void update_bicycle_position_and_heading(TownObjectRecord *object, TownObjectRecord *same_object,
                                         ObjectPosition *position, SpriteFrameState *sprite) {
    u32 heading;
    ObjectNodeHeader *player_node;
    s32 *saved_position;
    ObjectPosition *reference_position;

    player_node = &scene_object_list_anchor;
    if (player_node->update_callback != update_player_on_bicycle) {
        set_flagged_entry_values(bicycle_flagged_entry_lists, NULL);
        *bike_saved_position = position->x.v;
        saved_position = bike_saved_position;
        saved_position[BIKE_POSITION_Y] = position->y.v;
        saved_position[BIKE_POSITION_Z] = position->z.v;
        set_direction_animations(object, sprite, bicycle_update_entries);
        set_actor_motion_and_height_sprite(object, &same_object->collider.head, position, sprite);
        heading = (u16)object->heading;
        heading += ANGLE_STEP;
        heading &= ANGLE_QUARTER_TURN_ALIGN_MASK;
    } else {
        TownPlayerRecord *player = NODE_BODY(player_node);

        reference_position = &view_reference_entity;
        position->x.v = view_reference_entity.x.v;
        position->y.v = reference_position->y.v;
        position->z.v = reference_position->z.v;
        heading = (u16)player->display_facing;
    }
    object->heading = heading;
}
