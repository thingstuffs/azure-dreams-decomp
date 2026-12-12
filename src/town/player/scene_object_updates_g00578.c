/* Initialize and update enabled player scene objects. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A8BC8, CL:town/func_800A9234, CL:town/func_800A9334, CL:town/func_800A9410, PD:town/engine:800D0C78, PD:town/engine:800D0D54, PD:town/engine:80100E24, PD:town/engine:80100E28. */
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

/* Creates and initializes the enabled town object using its saved or default position. */
void initialize_enabled_scene_object(void) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TownObjectRecord *state;
    s32 *saved_position;
    void *object_resource;
    s32 *default_position;
    s32 coordinate;
    s32 default_z;
    s32 position_y;

    if (test_resident_bitmap_bit(F_get_bike) != 0) {
        if (test_resident_bitmap_bit(F_get_bike_b) != 0) {
            bicycle_update_entries = bicycle_fast_update_entries;
            *(void **)&bicycle_start_entries = bicycle_fast_start_entries;
            town_movement_speed = 0x260000;
        } else {
            bicycle_update_entries = bicycle_slow_update_entries;
            *(void **)&bicycle_start_entries = bicycle_slow_start_entries;
            town_movement_speed = 0x1C0000;
        }
        object = create_town_effect_object(&scene_object_list_anchor, 0, D_800A6684, 0);
        if (object != NULL) {
            position = object->position;
            object_resource = object->sprite;
            saved_position = bike_saved_position;
            position->x.v = bike_saved_position[0];
            state = NODE_BODY(object);
            position->y.v = saved_position[1];
            position->z.v = saved_position[2];
            position->z.w.i = query_lowered_transform_position(position);

            if ((u32)(position->z.v + 0x300000) > 0x400000U) {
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

            position_y = position->y.v;
            state->unk_A4 = position_y;
            state->unk_A0 = position_y;
            init_scene_list_node(state, position, &bicycle_collision_bounds);
            initialize_optional_object_state(state, position, object_resource, bicycle_object_state_handlers);
            initialize_object_entries(state, object_resource, (s32 *)D_80100E24_R);
            NODE_HEADER(state)->update_callback = D_800A6684;
            set_flagged_entry_values((u32 *)bicycle_flagged_entry_lists, 0);
        }
    }
}

/* Update the entity sprite and trigger effects when it crosses the height threshold. */
void update_entity_sprite_and_effects(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite)
{
    StackRecord effect_pos;
    s32 frame_index;
    s32 height_or_shade;

    ((EntityCallback)entity->state_callback.as_pv)(entity, entity, position, sprite);
    if (!(NODE_HEADER(entity)->flags & 0x8000)) {
        set_state_bytes_from_flags(update_object_and_clear_status_fields(position), entity);

        frame_index = quantize_heading_to_sector(entity->heading, (s16)entity->direction_count);
        if ((s16)entity->direction_index.as_u16 != frame_index) {
            select_record_entry_and_value(sprite, ((void **)entity->direction_animations)[frame_index], sprite->frame_index);
            entity->direction_index.as_u16 = frame_index;
        }

        if ((check_heading_past_half_sector(entity->heading, (s16)entity->direction_count) << 0x10) != 0) {
            sprite->flags |= 1;
        } else {
            sprite->flags &= 0xFFFE;
        }
                   /* MATCH: keep the flags store before call argument setup. */
        advance_sprite_animation_and_textures(sprite);

        if (position->y.v <= 0x06500000 && entity->unk_A0 > 0x06500000) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xFF;
            effect_pos.position.x = position->x.v;
            effect_pos.position.y = 0x06400000;
            effect_pos.position.z = position->z.v - 0x00280000;
            create_colored_scaled_effect(&effect_pos.position);
        } else if (position->y.v > 0x06500000 && entity->unk_A0 <= 0x06500000 &&
            entity->unk_A4 <= 0x06500000) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0xFF;
            effect_pos.position.x = position->x.v;
            effect_pos.position.y = 0x06600000;
            effect_pos.position.z = position->z.v - 0x00280000;
            create_shrinking_white_fade_effect(&effect_pos.position);
        } else {
            height_or_shade = sprite->color.c.r - 8;
            sprite->color.c.r = height_or_shade;
            if ((u32)(height_or_shade & 0xFF) < 0x80U) {
                sprite->color.c.r = 0x80;
            }
            height_or_shade = sprite->color.c.g - 0x10;
            sprite->color.c.g = height_or_shade;
            if ((u32)(height_or_shade & 0xFF) < 0x80U) {
                sprite->color.c.g = 0x80;
            }
            sprite->color.c.b = sprite->color.c.g;
        }
        entity->unk_A4 = entity->unk_A0;
        entity->unk_A0 = position->y.v;
    }
}

/* Initialize object state and position, then invoke its new callback. */
void start_bicycle_at_view_reference(TownObjectRecord *object, TownObjectRecord *state, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 *entries;

    state->scene_active = 0;
    entries = bicycle_start_entries[0];
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
    object->state_callback.as_pv = update_bicycle_position_and_heading;
    initialize_object_entries(object, sprite, entries);
    update_target_from_previous_state();
    motion->x.v = view_reference_entity.x.v;
    motion->y.v = view_reference_entity.y.v;
    motion->z.v = view_reference_entity.z.v;
    apply_pending_indexed_value(0xE5, (s32)read_and_clear_stored_value);
    set_flagged_entry_values((u32 *)bicycle_flagged_entry_lists, (s32)store_pending_value_and_get_source);
    update_bicycle_position_and_heading(object, state, motion, sprite);
}

/* Updates the actor position and rounds its heading, or restores the fixed position and heading. */
void update_bicycle_position_and_heading(TownObjectRecord *object, TownObjectRecord *update_context, ObjectPosition *position, SpriteFrameState *sprite) {
    u32 heading;
    ObjectNodeHeader *state;
    s32 *saved_position;
    ObjectPosition *fixed_position;

    state = &scene_object_list_anchor;
    if (state->update_callback != D_800A5638) {
        set_flagged_entry_values((u32 *)&bicycle_flagged_entry_lists, 0);
        *bike_saved_position = position->x.v;
        saved_position = bike_saved_position;
        saved_position[1] = position->y.v;
        saved_position[2] = position->z.v;
        initialize_object_entries(object, sprite, bicycle_update_entries);
        select_object_value_by_height_band(object, update_context, position, sprite);
        heading = ((u16)object->heading);
        heading += 0x200;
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
