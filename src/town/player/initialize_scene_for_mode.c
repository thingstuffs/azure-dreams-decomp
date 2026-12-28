#include "shared/monster_ids.h"
#include "shared/item_ids.h"
#include "town/map/variant_data.h"
#include "town/player/initialize_record_and_select_active_data.h"
#include "town/player/initialize_scene_for_mode_api.h"
#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/player/effect.h"
#include "town/player.h"
/* Initializes the town player scene and updates movement, camera rotation, and facing animations. */
#include "shared/sprite_frame_state.h"
#include "script_symbols.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/map/camera.h"
#include "shared/pad_state.h"
#include "town/player/initialize_scene_for_mode.h"
#include "slus/window_node_list_data.h"
#include "town/player/state_fields.h"
#include "slus/map_state.h"
#include "shared/tile_object.h"
#include "town/shop/item_lookup.h"
#include "town/person/position.h"
#include "town/map/object.h"
#include "town/scene/motion.h"
#include "town/scene/active_object_overlap_g00529.h"
#include "town/player/motion.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "engine/script.h"
#include "town/player/record.h"
#include "town/player/input.h"
#include "town/player/position_handlers.h"
#include "town/scene/hooks.h"
#include "town/map.h"
#include "engine/object.h"
#include "town/scene.h"
#include "town/player/position.h"

/* Sets up the player for a town scene; an alternate map state gets only a position and an idle node, scene 12 map 55
 * its own setup. */
void initialize_scene_for_mode(void)
{
    ObjectPosition *scene;
    SpriteFrameState *render;
    MapRuntimeState *state;
    ObjectNodeHeader *object;
    TownPlayerRecord *player;
    CollisionBounds *bounds;
    s32 neutral_color;
    u16 x_offset;
    u16 x_coord;
    u16 y_offset;
    u16 y_coord;
    u16 frame;

    scene = &view_reference_entity;
    camera_height_mode[0] = 0;
    camera_turn_lock[0] = 0;
    zero_words(scene, 6);
    render = &reference_tile_object;
    zero_words(render, 0xC);
    render->animation_resource = loaded_sprite_bundle_attributes;
    initialize_circular_list_head();

    bounds = &view_reference_bounds;
    init_scene_list_node(&town_actor_control.collider.head, scene, bounds);
    init_town_motion_list();
    init_secondary_list_record(&town_motion_list, scene, bounds);

    state = &map_runtime_state;
    if (state->scene_selector == SCENE_PLACE && state->map_index == 55) {
        spawn_minigame_player();
        return;
    }

    object = initialize_scene_object_in_buffer(0, &scene_object_list_anchor, 0x22);
    object->position = scene;
    object->sprite = render;

    if (state->no_player != 0) {
        TownRectangle *position_entry;

        object->update_callback = no_op_town_player_update;
        position_entry = state->position;
        scene->x.w.i = state->x_offset + position_entry->origin_x;
        scene->y.w.i = state->y_offset + position_entry->origin_y;
        scene->z.w.i = 0;
        copy_object_position_and_velocity(&town_position_reference_state, scene);
        return;
    }

    {
        TownRectangle *position_entry;

        object->update_callback = update_town_player;
        register_node(object, draw_player_with_terrain_overlay);
        neutral_color = COLOR_NEUTRAL;
        render->scale_x = render->scale_y = ONE;

        position_entry = state->position;
        x_offset = state->x_offset;
        x_coord = position_entry->origin_x;
        render->color.word = neutral_color;
        scene->x.w.i = x_offset + x_coord;
        y_offset = state->y_offset;
        y_coord = position_entry->origin_y;
        scene->z.w.i = -0x80;
        scene->y.w.i = y_offset + y_coord;
        scene->z.w.i = query_ground_height(scene);
        init_probe_sample_buffers();
        sync_collision_motion_xyz(scene);

        player = NODE_BODY(object);
        player->facing_sector = -1;
        frame = state->facing_angle;
        player->facing = frame;
        player->display_facing = frame;
        clear_resident_bitmap_bit(F_t_attack_enable);

        if (test_resident_bitmap_bit(F_player_mizugi) == 0) {
            player->sprite_mode = 0;
        } else {
            player->sprite_mode = 1;
        }

        render->animation_resource = loaded_sprite_bundle_attributes;
        if ((map_runtime_state.scene_selector != SCENE_PLACE) && (find_carried_item(MONSTER_KEWNE, ITEM_KIND_FAMILIAR) != 0)) {
            create_kewne_follower();
        }
    }
}

/* Sets up the town player for the scene: swaps the sprite bundle if F_player_mizugi changed, resets the player and
 * runs any pending scene initializer. */
void sync_player_swimsuit_sprite_and_run_init(void) {
    s32 disabled_flag;
    s32 enabled_flag;
    struct SpriteBundle **mode_result;
    ObjectPosition *work_state = &view_reference_entity;
    SpriteFrameState *update_state = &reference_tile_object;
    TownPlayerRecord *handler_state = &town_player_record;
    TownSceneInitCallback callback;

    if ((s32)NODE_HEADER(handler_state)->update_callback != (s32)no_op_town_player_update) {
        if (test_resident_bitmap_bit(F_player_mizugi) == 0) {
            handler_state->sprite_mode = 0;
            disabled_flag = test_resident_bitmap_bit(F_player_mizugi);
            if (disabled_flag != test_resident_bitmap_bit(F_player_mizugi_old)) {
                mode_result = load_town_sprite_bundle();
                loaded_sprite_bundle_attributes = mode_result;
                update_state->animation_resource = mode_result;
            }
        } else {
            handler_state->sprite_mode = 1;
            enabled_flag = test_resident_bitmap_bit(F_player_mizugi);
            if (enabled_flag != test_resident_bitmap_bit(F_player_mizugi_old)) {
                struct SpriteBundle **selected_mode;
                selected_mode = load_alternate_town_sprite_bundle();
                loaded_sprite_bundle_attributes = selected_mode;
                update_state->animation_resource = selected_mode;
            }
        }
        if (test_resident_bitmap_bit(F_player_mizugi) != 0) {
            set_resident_bitmap_bit(F_player_mizugi_old);
        } else {
            clear_resident_bitmap_bit(F_player_mizugi_old);
        }
        dispatch_selected_entry_if_nonzero(standing_direction_frames, handler_state, update_state);
        initialize_player_object(handler_state);
        save_player_pose_and_schedule_mode_dispatch(handler_state, work_state, update_state);
        stand_player_and_schedule_mode_dispatch(handler_state, work_state, update_state);
        callback = town_scene_init_callback;
        handler_state->sub_callback = dispatch_player_setup_on_script_or_timeout;
        handler_state->timer = 0x10;
        if (callback != NULL) {
            callback();
            town_scene_init_callback = 0;
        }
    }
}

/* Initialize the global record using its preceding value and player_reset_direction_frames. */
void set_player_reset_frames(void) {
    TownPlayerRecord *record = &town_player_record;
    dispatch_selected_entry_if_nonzero(player_reset_direction_frames, record, NODE_HEADER(record)->sprite);
}

/* plt_init_sleep_set: set the sleep initialization pointer. */
void plt_init_sleep_set(void) {
    town_scene_init_callback = &set_player_reset_frames;
}

/* Invokes initialize_scene_for_mode with no arguments. */
void initialize_scene_render_state(void) {
    initialize_scene_for_mode();
}

/* Invokes initialize_scene_for_mode with no arguments. */
void initialize_scene_render_object(void) {
    initialize_scene_for_mode();
}

/* Update the town player each frame: apply motion and collisions, run the action callback and turn the camera and the
 * sprite. The local update_work has a block of its own on purpose, to match the original. */
void update_town_player(TownPlayerRecord *owner, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectPosition *node;
    void *handler;
    MovingCollider *base;
    ObjectNodeHeader *object;
    SceneCollider *work;

    handler = owner->action_callback;
    if (handler != invoke_object_state_callback || handler != noop_player_scene_action) {
        apply_actor_control_offsets(position);
    }
    add_motion_deltas_to_position(position);

    handler = owner->action_callback;
    if (handler != invoke_object_state_callback || handler != noop_player_scene_action) {
        clamp_xy_and_stop_blocked_motion(position);
    }

    if (position->z.v > 0 && map_runtime_state.scene_selector != SCENE_PLACE && position->y.v > 0x03FFFFFF) {
        if (get_cell_height_limit_group(read_map_cell_at_world_position(position->x.w.i,
                                                  position->y.w.i)) == 0) {
            position->z.v = 0;
        }
    }

    store_position_and_compute_delta(position);

    work = &town_motion_list;
    work->angle = owner->facing;
    update_record_overlap_node(work);
    if (has_attached_state_type_1_or_3(work) != 0) {
        owner->carried_object = 0;
        run_town_object_script(work->selected);

        object = &window_node_list_storage.task.header;
        object->update_callback(NODE_BODY(object), 0, 0);

        if (is_runtime_script_or_map_change_pending() != 0) {
            base = &town_actor_control.collider;
            if (base->contact_counts[1] == 0 ||
                (node = base->slots[1]->position)->velocity_x.v != 0 ||
                node->velocity_y.v != 0 || node->velocity_z.v != 0) {
                {
                    struct SVECTOR **update_work;

                    update_work = &position_query_scratch;
                    set_height_and_slope_velocity(position, query_capped_surface_height(position, update_work), update_work);
                }
            }
            sync_collision_motion_xyz(position);
            if (owner->action_callback != invoke_object_state_callback) {
                save_player_pose_and_schedule_mode_dispatch(owner, (position), sprite);
            }
        }
    }

    resolve_collider_overlaps(&town_actor_control.collider, position);
    owner->action_callback(owner, position, sprite);

    if (NODE_HEADER(owner)->update_callback == update_player_on_bicycle) {
        turn_entity_toward_target(owner, position, sprite);
        return;
    }
    update_player_camera_turn_and_sprite(owner, position, sprite);
}

/* Updates camera rotation and facing after collision adjustment, then saves the reference position. */
void update_player_camera_turn_and_sprite(TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite) {
    GameWork *work = &g_game_work;
    TownStateHandler callback;
    s32 initial_flags;
    s32 flags;
    s32 movement;
    s32 index;

    clear_blocked_motion(motion);

    if (camera_turn_lock[0] == 0) {
        if ((u16)work->view.camera_rotation.parts.viewAngle >= ANGLE_HALF_TURN) {
            work->view.camera_rotation.parts.viewAngle |= 0xF000;
        }

        callback = player->action_callback;
        if (callback == invoke_object_state_callback || callback == &noop_player_scene_action ||
            is_runtime_script_or_map_change_pending() != 0) {
            if (map_runtime_state.scene_selector == SCENE_PLACE) {
                to_camera_zero_00();
            } else if (motion->y.w.i < 0x400) {
                center_camera_angle_by_player_y(motion);
            }
        } else if (map_runtime_state.scene_selector == SCENE_PLACE) {
            initial_flags = work->buttons;
            if (initial_flags & PAD_R1) {
                work->view.camera_rotation.parts.viewAngle -= 0x20;
                if (work->view.camera_rotation.parts.viewAngle < -0x1E0) {
                    work->view.camera_rotation.parts.viewAngle = -0x1E0;
                }
            } else if (initial_flags & PAD_L1) {
                work->view.camera_rotation.parts.viewAngle += 0x20;
                if (work->view.camera_rotation.parts.viewAngle > 0x1E0) {
                    work->view.camera_rotation.parts.viewAngle = 0x1E0;
                }
            } else {
                to_camera_zero_00();
            }
        } else if (motion->y.w.i < 0x400) {
            center_camera_angle_by_player_y(motion);
        } else {
            movement = estimate_vector_length(motion->velocity_x.v,
                                     motion->velocity_y.v);
            if (movement == 0) {
                work->view.camera_rotation.parts.viewAngle =
                    (work->view.camera_rotation.parts.viewAngle + 8) & 0xFFF0;
            }
            movement /= 0x10000;
            flags = work->buttons;
            if (flags & PAD_R1) {
                work->view.camera_rotation.parts.viewAngle -= 0x10 + movement;
            }
            if (flags & PAD_L1) {
                work->view.camera_rotation.parts.viewAngle += 0x10 + movement;
            }
        }
    }

    callback = player->action_callback;
    if ((callback == dispatch_actor_input_actions) ||
        (callback == update_actor_input_and_interaction)) {
        player->display_facing =
            step_angle_toward(player->display_facing,
                          player->facing, ANGLE_STEP);
    } else {
        player->display_facing = player->facing;
    }
    index = view_relative_angle_sector(player->display_facing);
    if (player->facing_sector != index) {
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite,
                      player->direction_frames[index],
                      sprite->frame_index, 0);
        player->facing_sector = index;
    }

    {

        if (town_scene_effect_flips[index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
    }
    update_overlap_origin_for_player_action(player, motion, sprite);
    step_actor_animation(sprite, 0);

    {
        ObjectPosition *state = &town_position_reference_state;

        copy_object_position_and_velocity(state, motion);
        if (camera_height_mode[0] == 0) {
            state->z.v = 0;
            return;
        }
        if (camera_height_mode[0] == 2) {
            state->z.v /= 2;
        }
    }
}

/*
 * to_camera_zero_00: Moves the camera offset toward zero in steps of 16.
 */
s32 to_camera_zero_00(void) {
    GameWork *camera_state = &g_game_work;
    s16 camera_offset = camera_state->view.camera_rotation.parts.viewAngle;
    s16 next_offset = camera_state->view.camera_rotation.parts.viewAngle;

    if (camera_offset != 0) {
        if (camera_offset > 0) {
            next_offset -= 0x10;
            camera_state->view.camera_rotation.parts.viewAngle = next_offset;
            if (next_offset < 0) {
                camera_state->view.camera_rotation.parts.viewAngle = 0;
            }
        } else if (camera_offset < 0) {
            next_offset += 0x10;
            camera_state->view.camera_rotation.parts.viewAngle = next_offset;
            if (next_offset > 0) {
                camera_state->view.camera_rotation.parts.viewAngle = 0;
            }
        }
    }

    return camera_state->view.camera_rotation.parts.viewAngle;
}

/* Turn the camera angle back toward zero: at once when Y is below 0x200, by four steps a call below 0x300, else by
 * two. */
void center_camera_angle_by_player_y(ObjectPosition *position) {
    s16 threshold_value = position->y.w.i;
    GameWork *state = &g_game_work;

    if (threshold_value < 0x200) {
        state->view.camera_rotation.parts.viewAngle = 0;
        return;
    }
    if (threshold_value < 0x300) {
        to_camera_zero_00();
        to_camera_zero_00();
    }
    to_camera_zero_00();
    to_camera_zero_00();
}

/* Returns without performing any work. */
void noop_player_scene_action(void) {
}

/* Return without performing any work. */
void no_op_scene_callback_b(void) {
}
