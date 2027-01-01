#include "town/player/initialize_scene_for_mode_api.h"
#include "shared/sprite_frame_state.h"
#include "town/player/bicycle/riding_controls_and_dismount.h"
#include "shared/game_work.h"
#include "town/player/effect.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/state_fields.h"
#include "town/map/camera.h"
#include "town/map/object.h"
#include "town/scene/motion.h"
#include "town/player/motion.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/window.h"
#include "town/player/record.h"
#include "town/map.h"
#include "shared/pad_state.h"
#include "town/player/begin_town_player_actions.h"
#include "town/system.h"

/* Restore the normal town player update, start a jump, shift Z by one unit less bicycle_dismount_z_offset and
 * add the overlay drawing. */
void dismount_bicycle_with_jump(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    s32 delta;
    s32 height;

    NODE_HEADER(player)->update_callback = update_town_player;
    begin_town_player_jump(player, position, sprite);
    delta = WORLD_UNITS(1);
    height = position->z.v;
    position->z.v =
        (height + delta) - bicycle_dismount_z_offset[0];
    register_node_if_unregistered(player, draw_player_with_terrain_overlay);
}

/* Town player update used on the bicycle: moves and collides, runs the action and pushes the player back from the low
 * Y limit. */
void update_player_on_bicycle(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    apply_actor_control_offsets(position);
    update_record_overlap_node(&town_motion_list);
    add_motion_deltas_to_position(position);
    clamp_xy_and_stop_blocked_motion(position);
    store_position_and_compute_delta(position);
    resolve_collider_overlaps(&town_actor_control.collider, position);
    player->action_callback(player, position, sprite);
    if (!(NODE_HEADER(player)->flags & NODE_REMOVE)) {
        if (position->y.v <= WORLD_UNITS(1616)) {
            position->y.v = WORLD_UNITS(1616);
            position->velocity_y.v = WORLD_UNITS(24);
            if (position->z.v > 0) {
                position->z.v = 0;
            }
        }
        if (NODE_HEADER(player)->update_callback == update_town_player) {
            update_player_camera_turn_and_sprite(player, position, sprite);
            return;
        }
        turn_entity_toward_target(player, position, sprite);
    }
}

/* Turns the player's shown facing toward the facing, one step aside while Left or Right steers the bicycle, and
 * updates the directional sprite. */
void turn_entity_toward_target(TownPlayerRecord *entity, struct ObjectPosition *position, SpriteFrameState *sprite) {
    void (*action_callback)();
    s16 *flip_table;
    ObjectPosition *reference_position;
    GameWork *input_state;
    s32 direction;
    s32 current_angle;
    s32 target_angle;

    input_state = &g_game_work;
    clear_blocked_motion(position);

    action_callback = entity->action_callback;
    if (action_callback == update_camera_steered_bicycle && (input_state->controller.held & PAD_RIGHT)) {
        target_angle = entity->facing;
        current_angle = entity->display_facing;
        target_angle -= ANGLE_STEP;
        entity->display_facing = step_angle_toward(current_angle, target_angle, ANGLE_STEP);
    } else if (action_callback == update_camera_steered_bicycle && (input_state->controller.held & PAD_LEFT)) {
        target_angle = entity->facing;
        current_angle = entity->display_facing;
        target_angle += ANGLE_STEP;
        entity->display_facing = step_angle_toward(current_angle, target_angle, ANGLE_STEP);
    } else {
        current_angle = entity->display_facing;
        target_angle = entity->facing;
        entity->display_facing = step_angle_toward(current_angle, target_angle, ANGLE_STEP);
    }
    direction = view_relative_angle_sector(entity->display_facing);
    if (entity->facing_sector != direction) {
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(
            sprite, entity->direction_frames[direction], sprite->frame_index, 0);
        entity->facing_sector = direction;
    }
    flip_table = town_scene_effect_flips;

    if (flip_table[direction] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
    step_actor_animation(sprite, 0);
    reference_position = &town_position_reference_state;

    copy_object_position_and_velocity(reference_position, position);
    reference_position->z.v = 0;
}

/*
 * Returns the integer Z coordinate times 0xC00 plus 0x30000 when fixed-point Z exceeds -0x400000;
 * returns zero otherwise.
 */
s32 compute_height_based_offset(ObjectPosition *position) {
    if (position->z.v > WORLD_UNITS(-64)) {
        return (position->z.w.i * 0xC00) + 0x30000;
    }
    return 0;
}

/* Update the rider's motion while turning the camera opposite the rider's facing and tilting it to -0x2B0. Start
 * camera steering when the timer is zero and the turn is complete. */
void update_object_view_transition(TownPlayerRecord *player, ObjectPosition *motion) {
    s32 shifted_ticks;
    s32 ticks_left;
    s16 threshold;
    s32 velocity_z_or_pitch;
    s16 yaw;
    s32 target_yaw;
    s32 yaw_delta;
    s32 pitch;
    u16 ticks;
    GameWork *town;
    ObjectPosition *coords;

    town = &g_game_work;
    resolve_collision_axis_order(motion);
    threshold = query_capped_surface_height(motion, &position_query_scratch);
    if (motion->z.w.i >= threshold) {
        set_height_and_slope_velocity(motion, threshold, &position_query_scratch);
    } else {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
            motion->velocity_z.v = 0;
            copy_z_to_collision_motion(motion);
        } else {
            add_vertical_gravity(motion);
        }
    }
    coords = &view_reference_entity;
    if (get_cell_height_limit_group(read_map_cell_at_world_position(coords->x.w.i, coords->y.w.i) & 0xFFFF) != 0) {
        velocity_z_or_pitch = motion->velocity_z.v - compute_height_based_offset(motion);
        motion->velocity_z.v = velocity_z_or_pitch;
    }
    apply_velocity_friction(motion);
    apply_velocity_friction(motion);
    target_yaw = (player->facing - ANGLE_HALF_TURN) & ANGLE_MASK;
    yaw = step_angle_toward(town->view.camera_rotation.parts.viewAngle, target_yaw, 0x80);
    town->view.camera_rotation.parts.viewAngle = yaw;
    yaw_delta = abs((yaw & ANGLE_MASK) - target_yaw);
    if (yaw_delta < 0x80) {
        town->view.camera_rotation.parts.viewAngle = target_yaw;
    }
    ticks = --player->timer;
    shifted_ticks = ticks << 16;
    ticks_left = shifted_ticks >> 16;
    velocity_z_or_pitch = -0x2B0;
    if (ticks_left <= 0) {
        player->timer = 0;
    }
    pitch = ticks_left > 0 ? (velocity_z_or_pitch -= town->view.camera_rotation.parts.camera_rotation_x,
                              velocity_z_or_pitch /= ticks_left,
                              (u16)town->view.camera_rotation.parts.camera_rotation_x + velocity_z_or_pitch)
                           : -0x2B0;
    town->view.camera_rotation.parts.camera_rotation_x = pitch;
    if ((player->timer == 0) && (town->view.camera_rotation.parts.viewAngle == target_yaw)) {
        player->timer = 0;
        player->action_callback = update_camera_steered_bicycle;
    }
}

/* TownPlayerRecord.ride_decision_or_race_phase chooses what follows the bicycle camera reset. */
enum BicycleCameraExit {
    BICYCLE_KEEP_RIDING = 0, /* Restore directional steering after Select levels the camera */
    BICYCLE_DISMOUNT = 1, /* Triangle makes the player jump off once the camera levels */
};

/* Rides the bicycle steered with the camera: Left and Right turn it, Circle drives, Triangle brakes and gets off,
 * Select changes to riding by direction. */
void update_camera_steered_bicycle(TownPlayerRecord *player, ObjectPosition *motion) {
    s32 rounded_speed;
    GameWork *input;
    s32 speed;
    s16 height_limit;
    s32 direction;
    s32 map_cell;
    s32 sound_period;

    input = &g_game_work;
    resolve_collision_axis_order((motion));

    player->timer--;
    if (player->timer <= 0) {
        player->timer = scale_random_by_limit(3) + 5;
        spawn_directional_effects(motion, (u16)scale_random_by_limit(2) + 2);
    }

    direction = ((u16)input->view.camera_rotation.parts.viewAngle + ANGLE_HALF_TURN) & ANGLE_MASK;
    player->facing = direction;

    if (input->controller.held & PAD_CIRCLE) {
        accelerate_toward_angle_capped(direction, town_movement_speed, motion);
        spawn_directional_effects(motion, (u16)scale_random_by_limit(1));
    }

    if (input->controller.held & PAD_TRIANGLE) {
        apply_velocity_friction((motion));
        if ((input->controller.held & (PAD_TRIANGLE | PAD_CIRCLE)) == PAD_CIRCLE) {
            apply_velocity_friction((motion));
        }
    } else {
        apply_velocity_friction((motion));
    }
    height_limit = query_capped_surface_height(motion, &position_query_scratch);
    if (motion->z.w.i >= height_limit) {
        set_height_and_slope_velocity((motion), height_limit, &position_query_scratch);
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion((motion));
    } else {
        add_vertical_gravity(motion);
    }
    map_cell = read_map_cell_at_world_position(view_reference_entity.x.w.i, view_reference_entity.y.w.i);
    if (get_cell_height_limit_group(map_cell) != 0) {
        motion->velocity_z.v -= compute_height_based_offset((motion));
    }

    speed = estimate_vector_length(motion->velocity_x.v, motion->velocity_y.v);
    if (town_movement_speed != 0) {
        s32 speed_delta;
        speed_delta = town_movement_speed - speed;
        sound_period = (((speed_delta < 0 ? -speed_delta : speed_delta) * 7) / town_movement_speed) + 2;
        if ((input->frame_counter % sound_period) == 0) {
            SD_Call(AUDIO_TOWN_BICYCLE_RIDE);
        }
    }

    if (speed == 0) {
        input->view.camera_rotation.parts.viewAngle = (input->view.camera_rotation.parts.viewAngle + 8) & 0xFFF0;
    } else {
        if ((input->controller.held & (PAD_TRIANGLE | PAD_CIRCLE)) == PAD_TRIANGLE) {
            speed = (town_movement_speed * 3) / 2;
        }
    }
    rounded_speed = speed;
    if (speed < 0) {
        s32 rounding_bias;
        rounding_bias = 0xFFFF;
        rounded_speed = speed + rounding_bias;
    }
    speed = rounded_speed >> 16;

    if (input->controller.held & PAD_RIGHT) {
        s32 angle;
        angle = (u16)input->view.camera_rotation.parts.viewAngle;
        angle -= 0x10;
        angle -= speed;
        input->view.camera_rotation.parts.viewAngle = angle;
        spawn_directional_effects(motion, (u16)scale_random_by_limit(1));
    }

    if (input->controller.held & PAD_LEFT) {
        s32 angle;
        angle = (u16)input->view.camera_rotation.parts.viewAngle;
        angle += 0x10;
        angle += speed;
        input->view.camera_rotation.parts.viewAngle = angle;
        spawn_directional_effects(motion, (u16)scale_random_by_limit(1));
    }

    if ((input->controller.pressed & PAD_TRIANGLE) && (town_actor_control.collider.contact_counts[CONTACT_MIN_Z] ==
                                                       0)) {
        player->action_callback = level_bicycle_camera_then_switch_controls;
        player->timer = 8;
        player->ride_decision_or_race_phase = BICYCLE_DISMOUNT;
        return;
    }

    if (input->controller.pressed & PAD_SELECT) {
        player->action_callback = level_bicycle_camera_then_switch_controls;
        player->timer = 8;
        player->ride_decision_or_race_phase = BICYCLE_KEEP_RIDING;
    }
}

/* Settles the player while the camera swings back; when the timer is over and the camera is straight, restores the
 * normal update or town movement action by the player's state. */
void level_bicycle_camera_then_switch_controls(TownPlayerRecord *player, ObjectPosition *position,
                                               struct SpriteFrameState *sprite) {
    s32 shifted_ticks;
    s32 ticks;
    s16 threshold;
    s32 velocity_z_or_pitch;
    s16 angle;
    s32 pitch;
    u16 ticks_left;
    GameWork *scene_state;
    struct SVECTOR **slope_vector;

    scene_state = &g_game_work;
    resolve_collision_axis_order((position));
    slope_vector = &position_query_scratch;
    threshold = query_capped_surface_height(position, slope_vector);
    if (position->z.w.i >= threshold) {
        set_height_and_slope_velocity((position), threshold, slope_vector);
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        position->velocity_z.v = 0;
        copy_z_to_collision_motion((position));
    } else {
        add_vertical_gravity(position);
    }

    if (get_cell_height_limit_group(
            read_map_cell_at_world_position(view_reference_entity.x.w.i, view_reference_entity.y.w.i) & 0xFFFF) != 0) {
        velocity_z_or_pitch = position->velocity_z.v - compute_height_based_offset((position));
        position->velocity_z.v = velocity_z_or_pitch;
    }
    apply_velocity_friction((position));
    apply_velocity_friction((position));
    angle = step_angle_toward(scene_state->view.camera_rotation.parts.viewAngle, 0, 0x80);
    scene_state->view.camera_rotation.parts.viewAngle = angle;
    if ((angle & ANGLE_MASK) < 0x80) {
        scene_state->view.camera_rotation.parts.viewAngle = 0;
    }
    ticks_left = --player->timer;
    shifted_ticks = ticks_left << 16;
    ticks = shifted_ticks >> 16;
    velocity_z_or_pitch = -0x280;
    if (ticks <= 0) {
        player->timer = 0;
    }
    pitch = ticks > 0 ? (velocity_z_or_pitch -= scene_state->view.camera_rotation.parts.camera_rotation_x,
                         velocity_z_or_pitch /= ticks,
                         (u16)scene_state->view.camera_rotation.parts.camera_rotation_x + velocity_z_or_pitch)
                      : -0x280;
    scene_state->view.camera_rotation.parts.camera_rotation_x = pitch;
    if ((player->timer == 0) &&
        (scene_state->view.camera_rotation.parts.viewAngle == 0)) {
        if (player->ride_decision_or_race_phase != BICYCLE_KEEP_RIDING) {
            dismount_bicycle_with_jump(player, (position), sprite);
        } else {
            player->timer = 0;
            player->action_callback = update_town_movement_and_actions;
        }
    }
}

/* Updates town movement, terrain response, facing, and action state from input. */
void update_town_movement_and_actions(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *globals;
    u16 random_choice;
    s32 tile_id;
    s32 speed;
    s32 speed_delta;
    s32 sound_interval;
    s32 input_flags;
    s32 turn_angle;
    s16 direction;
    s16 ground_height;

    globals = &g_game_work;
    resolve_collision_axis_order(position);

    player->timer--;
    if (player->timer <= 0) {
        player->timer = scale_random_by_limit(3) + 5;
        random_choice = scale_random_by_limit(2);
        spawn_directional_effects(position, random_choice + 2);
    }

    input_flags = globals->controller.held;
    if (input_flags & PAD_DIRECTIONS) {
        store_input_angle(player);
        direction = input_angle_with_offset(globals->controller.held,
                                            globals->view.camera_rotation.parts.viewAngle);
        if (direction != -1) {
            accelerate_toward_angle_capped(direction, town_movement_speed, position);
        }
        random_choice = scale_random_by_limit(1);
        spawn_directional_effects(position, random_choice);
    } else {
        if (input_flags & PAD_TRIANGLE) {
            apply_velocity_friction(position);
        }
        apply_velocity_friction(position);
    }

    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if (position->z.w.i >= ground_height) {
        set_height_and_slope_velocity((position), ground_height, &position_query_scratch);
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        position->velocity_z.v = 0;
        copy_z_to_collision_motion((position));
    } else {
        add_vertical_gravity(position);
    }
    tile_id = read_map_cell_at_world_position(view_reference_entity.x.w.i,
                                              view_reference_entity.y.w.i);
    if (get_cell_height_limit_group(tile_id) != 0) {
        position->velocity_z.v -= compute_height_based_offset(position);
    }

    speed = estimate_vector_length(position->velocity_x.v,
                                   position->velocity_y.v);
    if (town_movement_speed != 0) {
        speed_delta = abs(town_movement_speed - speed);
        sound_interval = (s32)(speed_delta * 7U) / town_movement_speed;
        if ((globals->frame_counter % (sound_interval + 2)) == 0) {
            SD_Call(AUDIO_TOWN_BICYCLE_RIDE);
        }
    }

    if (speed == 0) {
        globals->view.camera_rotation.parts.viewAngle =
            (globals->view.camera_rotation.parts.viewAngle + 8) & 0xFFF0;
    }

    speed /= WORLD_UNITS(1);
    if (globals->controller.held & PAD_L1) {
        turn_angle = (u16)globals->view.camera_rotation.parts.viewAngle + 0x10;
        globals->view.camera_rotation.parts.viewAngle = turn_angle + speed;
    }
    if (globals->controller.held & PAD_R1) {
        turn_angle = (u16)globals->view.camera_rotation.parts.viewAngle - 0x10;
        globals->view.camera_rotation.parts.viewAngle = turn_angle - speed;
    }

    if ((globals->controller.pressed & PAD_TRIANGLE) &&
        (town_actor_control.collider.contact_counts[CONTACT_MIN_Z] == 0)) {
        dismount_bicycle_with_jump(player, position, sprite);
        return;
    }

    if (globals->controller.pressed & PAD_SELECT) {
        player->action_callback = &update_object_view_transition;
        player->timer = 8;
    }
}
