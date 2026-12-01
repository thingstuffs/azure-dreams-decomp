#include "town/player/initialize_scene_for_mode_api.h"
#include "shared/sprite_frame_state.h"
/* Initialize effect and adjust value.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800A7E6C, CL:town/func_800A8134.
 */
#include "town/player/effect/initialize_effect_and_adjust_value_g01140.h"
#include "shared/game_work.h"
#include "town/player/effect.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/state_fields.h"
#include "town/map/object.h"
#include "town/scene/motion.h"
#include "town/player/motion.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/window.h"
#include "town/player/record.h"
#include "town/map.h"

/* Initialize the object and adjust its record value before final setup. */
void initialize_effect_and_adjust_value(void *object, ObjectPosition *record, struct SpriteFrameState *sprite) {
    s32 delta;
    s32 height;

    ((S_800A55CC_0_pre *)object)[-1].unk_00 = ((M2C_UNK *)rebuild_menu_node_list);
    initialize_actor_action_state(object, record, sprite);
    {
        delta = 0x10000;
        height = record->z.v;
        record->z.v =
            (height + delta) - D_800D0CC0[0];
        register_node_if_unregistered(object, draw_entry_overlays);
    }
}

/* Updates the record, invokes its handler, clamps values, and dispatches follow-up processing. */
void update_effect_record_and_dispatch(TownPlayerRecord *handler, ObjectPosition *record, SpriteFrameState *sprite) {
    apply_actor_control_offsets(record);
    update_record_overlap_node(&town_motion_list);
    add_motion_deltas_to_position(record);
    update_object_and_clear_status_fields(record);
    store_position_and_compute_delta((s32 *)(record));
    resolve_collider_overlaps(&town_actor_control.collider, record);
    ((Rec_func_8009431C_arg0 *)handler)->unk_00.as_x78b360(handler, record, (s32)sprite);
    if (!(((S_800A5638_0_pre *)handler)[-1].unk_0E & 0x8000)) {
        if (record->y.v <= 0x06500000) {
            record->y.v = 0x06500000;
            record->velocity_y.v = 0x180000;
            if (record->z.v > 0) {
                record->z.v = 0;
            }
        }
        if (((S_800A5638_0_pre *)handler)[-1].unk_00 == ((s32 *)rebuild_menu_node_list)) {
            process_scene_record_update(handler, record, sprite);
            return;
        }
        turn_entity_toward_target(handler, record, sprite);
    }
}

/* Turn the entity toward its target angle and update its directional sprite. */
void turn_entity_toward_target(TownPlayerRecord *entity, struct ObjectPosition *transform, SpriteFrameState *sprite) {
    GameWork *input_state;
    s32 direction;
    s32 current_angle;
    s32 target_angle;

    input_state = &g_game_work;
    clear_blocked_motion(transform);
    {
        void *entity_type;

        entity_type = entity->action_callback;
        if (entity_type == (u8 *)update_actor_movement_and_actions && (input_state->buttons & 0x2000)) {
            target_angle = entity->facing;
            current_angle = entity->display_facing;
            target_angle -= 0x200;
            entity->display_facing = step_angle_toward(current_angle, target_angle, 0x200);
        } else if (entity_type == (u8 *)update_actor_movement_and_actions && (input_state->buttons & 0x8000)) {
            target_angle = entity->facing;
            current_angle = entity->display_facing;
            target_angle += 0x200;
            entity->display_facing = step_angle_toward(current_angle, target_angle, 0x200);
        } else {
            current_angle = entity->display_facing;
            target_angle = entity->facing;
            entity->display_facing = step_angle_toward(current_angle, target_angle, 0x200);
        }
    }
    direction = view_relative_angle_sector(entity->display_facing);
    if (entity->facing_sector != direction) {
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags((void *)sprite,
                      *(*(u8 **)((u8 *)entity + 0x1C) + direction),
                      sprite->unk_04, 0);
        entity->facing_sector = direction;
    }
    {
        s16 *flip_table = town_scene_effect_flips;
        u16 sprite_flags;

        if (flip_table[direction] != 0) {
            sprite->flags |= 1;
        } else {
            sprite->flags &= 0xFFFE;
        }
    }
    step_actor_animation(sprite, 0);
    {
        u8 *render_state = town_position_reference_state;

        copy_object_position_and_velocity(render_state, transform);
        *(s32 *)(render_state + 8) = 0;
    }
}

/*
 * Returns the integer Z coordinate times 0xC00 plus 0x30000 when fixed-point Z exceeds -0x400000;
 * returns zero otherwise.
 */
s32 compute_height_based_offset(ObjectPosition *state) {
    if (state->z.v > -0x400000) {
        return (state->z.w.i * 0xC00) + 0x30000;
    }
    return 0;
}

/* Updates the object and interpolates town angles before advancing the state. */
void update_object_view_transition(S_800A58CC_2 *state_arg, ObjectPosition *object) {
    s16 threshold;
    s32 pitch_step;
    s16 yaw;
    ObjectPosition *object_ref;
    s32 target_yaw;
    s32 yaw_delta;
    s32 pitch;
    u16 ticks;
    GameWork *town;
    ObjectPosition *coords;

         /* MATCH: Order the s2 parameter copy before the s0 copy. */
    object_ref = object;
    town = &g_game_work;
    resolve_collision_axis_order((object_ref));
    threshold = query_capped_surface_height(object_ref, &position_query_scratch);
    if (object_ref->z.w.i >= threshold) {
        set_height_and_slope_velocity((object_ref), threshold, (struct TownVec **)(&position_query_scratch));
    } else {
        if (D_800D0000[-0x311] != 0) {
            object_ref->velocity_z.v = 0;
            copy_z_to_collision_motion((object_ref));
        } else {
            add_vertical_gravity(object_ref);
        }
    }
    coords = &view_reference_entity;
    if (check_masked_value_in_current_range(read_map_cell_at_world_position(coords->x.w.i, coords->y.w.i) & 0xFFFF) != 0) {
        pitch_step = object_ref->velocity_z.v - compute_height_based_offset((object_ref));
        object_ref->velocity_z.v = pitch_step;
    }
    apply_velocity_friction((object_ref));
    apply_velocity_friction((object_ref));
    target_yaw = (state_arg->unk_10 - 0x800) & 0xFFF;
    yaw = step_angle_toward(town->view.camera_rotation.parts.viewAngle, target_yaw, 0x80);
    town->view.camera_rotation.parts.viewAngle = yaw;
    yaw_delta = abs((yaw & 0xFFF) - target_yaw);
    if (yaw_delta < 0x80) {
        town->view.camera_rotation.parts.viewAngle = target_yaw;
    }
    ticks = state_arg->unk_0A - 1;
    state_arg->unk_0A = ticks;
    {
        s32 shifted_ticks;
        s32 ticks_left;
        shifted_ticks = (s32) ticks << 16;
        ticks_left = shifted_ticks >> 16;
        pitch_step = -0x2B0;
        if (ticks_left <= 0) {
            state_arg->unk_0A = 0;
        }
        pitch = ticks_left > 0
            ? (pitch_step -= town->view.camera_rotation.parts.camera_rotation_x, pitch_step /= ticks_left,
               ((u16)town->view.camera_rotation.parts.camera_rotation_x) + pitch_step)
        : -0x2B0;
        town->view.camera_rotation.parts.camera_rotation_x = pitch;
    }
    if ((state_arg->unk_0A == 0) && (town->view.camera_rotation.parts.viewAngle == target_yaw)) {
        state_arg->unk_0A = 0;
        state_arg->unk_00 = update_actor_movement_and_actions;
    }
}

/* Update actor movement, height, turning, and action state from input. */
void update_actor_movement_and_actions(State *state, ObjectPosition *actor) {
    GameWork *input;
    s32 speed;
    s16 height_limit;
    s32 direction;
    s32 world_value;
    s32 sound_period;

    input = &g_game_work;
    resolve_collision_axis_order((actor));

    state->timer--;
    if ((s16)state->timer <= 0) {
        state->timer = scale_random_by_limit(3) + 5;
        spawn_directional_effects(actor, (u16)scale_random_by_limit(2) + 2);
    }

    direction = (((u16)input->view.camera_rotation.parts.viewAngle) + 0x800) & 0xFFF;
    state->direction = direction;

    if (((u32)input->buttons) & 0x20) {
        accelerate_toward_angle_capped(direction, town_movement_speed, actor);
        spawn_directional_effects(actor, (u16)scale_random_by_limit(1));
    }

    if (((u32)input->buttons) & 0x10) {
        apply_velocity_friction((actor));
        if ((((u32)input->buttons) & 0x30) == 0x20) {
            apply_velocity_friction((actor));
        }
    } else {
        apply_velocity_friction((actor));
    }
    height_limit = query_capped_surface_height(actor, &position_query_scratch);
    if (actor->z.w.i >= height_limit) {
        set_height_and_slope_velocity((actor), height_limit, (struct TownVec **)(&position_query_scratch));
    } else if (town_actor_control.collider.pending_flags[1] != 0) {
        actor->velocity_z.v = 0;
        copy_z_to_collision_motion((actor));
    } else {
        add_vertical_gravity(actor);
    }
    world_value = read_map_cell_at_world_position(view_reference_entity.x.w.i, view_reference_entity.y.w.i);
    if (check_masked_value_in_current_range((u16)world_value) != 0) {
        actor->velocity_z.v -= compute_height_based_offset((actor));
    }

    speed = estimate_vector_length(actor->velocity_x.v, actor->velocity_y.v);
    if (town_movement_speed != 0) {
        {
            s32 speed_delta;
            speed_delta = town_movement_speed - speed;
            sound_period = (((speed_delta < 0 ? -speed_delta : speed_delta) * 7) / town_movement_speed) + 2;
        }
        {
            u16 tick_count;
            tick_count = input->frame_counter;
            if ((tick_count % sound_period) == 0) {
                SD_Call(0x60A);
            }
        }
    }

    if (speed == 0) {
        input->view.camera_rotation.parts.viewAngle = (((u16)input->view.camera_rotation.parts.viewAngle) + 8) & 0xFFF0;
    } else {
        if ((((u32)input->buttons) & 0x30) == 0x10) {
            speed = (town_movement_speed * 3) / 2;
        }
    }
    {
        s32 rounded_speed;
        rounded_speed = speed;
        if (speed < 0) {
            s32 rounding_bias;
            rounding_bias = 0xFFFF;
            rounded_speed = speed + rounding_bias;
        }
        speed = rounded_speed >> 16;
    }

    if ((*(u32 *)&input->buttons) & 0x2000) {
        {
            s32 angle;
            angle = ((u16)input->view.camera_rotation.parts.viewAngle);
            angle = angle - 0x10;
            angle = angle - speed;
            input->view.camera_rotation.parts.viewAngle = angle;
        }
        spawn_directional_effects(actor, (u16)scale_random_by_limit(1));
    }

    if ((*(u32 *)&input->buttons) & 0x8000) {
        {
            s32 angle;
            angle = ((u16)input->view.camera_rotation.parts.viewAngle);
            angle = angle + 0x10;
            angle = angle + speed;
            input->view.camera_rotation.parts.viewAngle = angle;
        }
        spawn_directional_effects(actor, (u16)scale_random_by_limit(1));
    }

    if ((((u32)input->pressed_buttons) & 0x10) && (town_actor_control.collider.pending_flags[0] == 0)) {
        state->callback = &D_800A5DF8;
        state->timer = 8;
        state->mode = 1;
        return;
    }

    if (((u32)input->pressed_buttons) & 0x100) {
        state->callback = &D_800A5DF8;
        state->timer = 8;
        state->mode = 0;
    }
}

/* Updates the actor effect and eases scene values before advancing the state. */
void update_actor_effect_transition(S_800A5DF8_4 *state, ObjectPosition *actor, struct SpriteFrameState *sprite) {
    s16 threshold;
    s32 offset_step;
    s16 angle;
    s32 next_offset;
    u16 ticks_left;
    register GameWork *scene_state;
    register s32 *effect_data;

    scene_state = &g_game_work;
    resolve_collision_axis_order((actor));
    effect_data = &position_query_scratch;
    threshold = query_capped_surface_height(actor, effect_data);
    if (actor->z.w.i >= threshold) {
        set_height_and_slope_velocity((actor), threshold, (struct TownVec **)(effect_data));
    } else if (town_actor_control.collider.pending_flags[1] != 0) {
        actor->velocity_z.v = 0;
        copy_z_to_collision_motion((actor));
    } else {
        add_vertical_gravity(actor);
    }

    if (check_masked_value_in_current_range(read_map_cell_at_world_position(view_reference_entity.x.w.i, view_reference_entity.y.w.i) & 0xFFFF) != 0) {
        offset_step = actor->velocity_z.v - compute_height_based_offset((actor));
        actor->velocity_z.v = offset_step;
    }
    apply_velocity_friction((actor));
    apply_velocity_friction((actor));
    angle = step_angle_toward(scene_state->view.camera_rotation.parts.viewAngle, 0, 0x80);
    scene_state->view.camera_rotation.parts.viewAngle = angle;
    if ((angle & 0xFFF) < 0x80) {
        scene_state->view.camera_rotation.parts.viewAngle = 0;
    }
    ticks_left = state->unk_0A - 1;
    state->unk_0A = ticks_left;
    {
        s32 shifted_ticks;
        s32 ticks;
        shifted_ticks = (s32) ticks_left << 16;
        ticks = shifted_ticks >> 16;
        offset_step = -0x280;
        if (ticks <= 0) {
            state->unk_0A = 0;
        }
        next_offset = ticks > 0
            ? (offset_step -= scene_state->view.camera_rotation.parts.camera_rotation_x, offset_step /= ticks,
               ((u16)scene_state->view.camera_rotation.parts.camera_rotation_x) + offset_step)
        : -0x280;
        scene_state->view.camera_rotation.parts.camera_rotation_x = next_offset;
    }
    if ((state->unk_0A == 0) &&
        (scene_state->view.camera_rotation.parts.viewAngle == 0)) {
        if (state->unk_08 != 0) {
            initialize_effect_and_adjust_value(state, (actor), sprite);
        } else {
            state->unk_0A = 0;
            state->unk_00 = D_800A5FDC;
        }
    }

    return;
}

/* Updates town movement, terrain response, facing, and action state from input. */
void update_town_movement_and_actions(TownPlayerRecord *state, ObjectPosition *table, SpriteFrameState *sprite)
{
    GameWork *globals;
    s32 random_choice;
    s32 tile_id;
    s32 speed;
    s32 speed_delta;
    s32 sound_interval;
    s32 input_flags;
    s32 turn_angle;
    s16 direction;
    s16 ground_height;

    globals = &g_game_work;
    resolve_collision_axis_order(table);

    state->timer--;
    if ((s16)state->timer <= 0) {
        state->timer = scale_random_by_limit(3) + 5;
        random_choice = scale_random_by_limit(2);
        spawn_directional_effects(table, (u16)random_choice + 2);
    }

    input_flags = globals->buttons;
    if (input_flags & 0xF000) {
        store_input_angle(state);
        direction = input_angle_with_offset(globals->buttons,
                                  globals->view.camera_rotation.parts.viewAngle);
        if (direction != -1) {
            accelerate_toward_angle_capped(direction, town_movement_speed, table);
        }
        random_choice = scale_random_by_limit(1);
        spawn_directional_effects(table, (u16)random_choice);
    } else {
        if (input_flags & 0x10) {
            apply_velocity_friction(table);
        }
        apply_velocity_friction(table);
    }

    ground_height = query_capped_surface_height(table, &position_query_scratch);
    if (table->z.w.i >= ground_height) {
        set_height_and_slope_velocity((table), ground_height, (struct TownVec **)(&position_query_scratch));
    } else if (town_actor_control.collider.pending_flags[1] != 0) {
        table->velocity_z.v = 0;
        copy_z_to_collision_motion((table));
    } else {
        add_vertical_gravity(table);
    }
    tile_id = read_map_cell_at_world_position(view_reference_entity.x.w.i,
                            view_reference_entity.y.w.i);
    if (check_masked_value_in_current_range((u16)tile_id) != 0) {
        table->velocity_z.v -= compute_height_based_offset(table);
    }

    speed = estimate_vector_length(table->velocity_x.v,
                          table->velocity_y.v);
    if (town_movement_speed != 0) {
        speed_delta = abs(town_movement_speed - speed);
        sound_interval = (s32)((u32)speed_delta * 7U) / town_movement_speed;
        if ((globals->frame_counter % (sound_interval + 2)) == 0) {
            SD_Call(0x60A);
        }
    }

    if (speed == 0) {
        globals->view.camera_rotation.parts.viewAngle =
            (((u16)globals->view.camera_rotation.parts.viewAngle) + 8) & 0xFFF0;
    }

    speed /= 0x10000;
    if (globals->buttons & 4) {
        turn_angle = ((u16)globals->view.camera_rotation.parts.viewAngle) + 0x10;
        globals->view.camera_rotation.parts.viewAngle = turn_angle + speed;
    }
    if (globals->buttons & 8) {
        turn_angle = ((u16)globals->view.camera_rotation.parts.viewAngle) - 0x10;
        globals->view.camera_rotation.parts.viewAngle = turn_angle - speed;
    }

    if (((globals->pressed_buttons) & 0x10) &&
        (town_actor_control.collider.pending_flags[0] == 0)) {
        initialize_effect_and_adjust_value(state, table, sprite);
        return;
    }

    if ((globals->pressed_buttons) & 0x100) {
        ((S_800A5FDC_0 *)state)->unk_00 = (s32)&map_view_transition_address;
        state->timer = 8;
    }
    return;
}
