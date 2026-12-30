#include "shared/monster_ids.h"
#include "shared/item_ids.h"
#include "town/map/variant_data.h"
#include "town/player/save_player_pose_and_schedule_mode_dispatch.h"
#include "town/player/initialize_scene_for_mode_api.h"
#include "town/player/stand_player_and_schedule_mode_dispatch.h"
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
#include "town/system/collision/collider_overlap_tests.h"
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
    ObjectPosition *player_position;
    SpriteFrameState *render;
    MapRuntimeState *map_state;
    ObjectNodeHeader *object;
    TownPlayerRecord *player;
    CollisionBounds *bounds;
    s32 neutral_color;
    u16 x_offset;
    u16 x_coord;
    u16 y_offset;
    u16 y_coord;
    u16 facing;

    player_position = &view_reference_entity;
    camera_height_mode[0] = 0;
    camera_turn_lock[0] = 0;
    zero_words(player_position, OBJECT_POSITION_WORDS);
    render = &reference_tile_object;
    zero_words(render, SPRITE_FRAME_STATE_WORDS);
    render->animation_resource = loaded_sprite_bundle_attributes;
    initialize_circular_list_head();

    bounds = &view_reference_bounds;
    init_scene_list_node(&town_actor_control.collider.head, player_position, bounds);
    init_town_motion_list();
    init_secondary_list_record(&town_motion_list, player_position, bounds);

    map_state = &map_runtime_state;
    if (map_state->scene_selector == SCENE_PLACE && map_state->map_index == 55) {
        spawn_minigame_player();
        return;
    }

    object = initialize_scene_object_in_buffer(0, &scene_object_list_anchor, TOWN_PLAYER_NODE_WORDS);
    object->position = player_position;
    object->sprite = render;

    if (map_state->no_player != 0) {
        TownRectangle *position_entry;

        object->update_callback = no_op_town_player_update;
        position_entry = map_state->position;
        player_position->x.w.i = map_state->x_offset + position_entry->origin_x;
        player_position->y.w.i = map_state->y_offset + position_entry->origin_y;
        player_position->z.w.i = 0;
        copy_object_position_and_velocity(&town_position_reference_state, player_position);
        return;
    }

    {
        TownRectangle *position_entry;

        object->update_callback = update_town_player;
        register_node(object, draw_player_with_terrain_overlay);
        neutral_color = COLOR_NEUTRAL;
        render->scale_x = render->scale_y = ONE;

        position_entry = map_state->position;
        x_offset = map_state->x_offset;
        x_coord = position_entry->origin_x;
        render->color.word = neutral_color;
        player_position->x.w.i = x_offset + x_coord;
        y_offset = map_state->y_offset;
        y_coord = position_entry->origin_y;
        player_position->z.w.i = -0x80;
        player_position->y.w.i = y_offset + y_coord;
        player_position->z.w.i = query_ground_height(player_position);
        init_probe_sample_buffers();
        sync_collision_motion_xyz(player_position);

        player = NODE_BODY(object);
        player->facing_sector = TOWN_SECTOR_UNSET;
        facing = map_state->facing_angle;
        player->facing = facing;
        player->display_facing = facing;
        clear_resident_bitmap_bit(F_t_attack_enable);

        if (test_resident_bitmap_bit(F_player_mizugi) == 0) {
            player->sprite_mode = TOWN_SPRITE_NORMAL;
        } else {
            player->sprite_mode = TOWN_SPRITE_SWIMSUIT;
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
    struct SpriteBundle **sprite_bundle;
    ObjectPosition *player_position = &view_reference_entity;
    SpriteFrameState *player_sprite = &reference_tile_object;
    TownPlayerRecord *player = &town_player_record;
    TownSceneInitCallback callback;

    if ((s32)NODE_HEADER(player)->update_callback != (s32)no_op_town_player_update) {
        if (test_resident_bitmap_bit(F_player_mizugi) == 0) {
            s32 swimsuit_enabled;

            player->sprite_mode = TOWN_SPRITE_NORMAL;
            swimsuit_enabled = test_resident_bitmap_bit(F_player_mizugi);
            if (swimsuit_enabled != test_resident_bitmap_bit(F_player_mizugi_old)) {
                sprite_bundle = load_town_sprite_bundle();
                loaded_sprite_bundle_attributes = sprite_bundle;
                player_sprite->animation_resource = sprite_bundle;
            }
        } else {
            s32 swimsuit_enabled;

            player->sprite_mode = TOWN_SPRITE_SWIMSUIT;
            swimsuit_enabled = test_resident_bitmap_bit(F_player_mizugi);
            if (swimsuit_enabled != test_resident_bitmap_bit(F_player_mizugi_old)) {
                struct SpriteBundle **alternate_bundle;
                alternate_bundle = load_alternate_town_sprite_bundle();
                loaded_sprite_bundle_attributes = alternate_bundle;
                player_sprite->animation_resource = alternate_bundle;
            }
        }
        if (test_resident_bitmap_bit(F_player_mizugi) != 0) {
            set_resident_bitmap_bit(F_player_mizugi_old);
        } else {
            clear_resident_bitmap_bit(F_player_mizugi_old);
        }
        dispatch_selected_entry_if_nonzero(standing_direction_frames, player, player_sprite);
        initialize_player_object(player);
        save_player_pose_and_schedule_mode_dispatch(player, player_position, player_sprite);
        stand_player_and_schedule_mode_dispatch(player, player_position, player_sprite);
        callback = town_scene_init_callback;
        player->sub_callback = dispatch_player_setup_on_script_or_timeout;
        player->timer = 0x10;
        if (callback != NULL) {
            callback();
            town_scene_init_callback = 0;
        }
    }
}

/* Gives the town player the facing frames of player_reset_direction_frames. */
void set_player_reset_frames(void) {
    TownPlayerRecord *player = &town_player_record;
    dispatch_selected_entry_if_nonzero(player_reset_direction_frames, player, NODE_HEADER(player)->sprite);
}

/* plt_init_sleep_set: has the next scene setup give the player the player_reset_direction_frames frames. */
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
 * sprite. The local slope_vector has a block of its own on purpose, to match the original. */
void update_town_player(TownPlayerRecord *owner, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectPosition *slot_position;
    void *handler;
    MovingCollider *collider;
    ObjectNodeHeader *object;
    SceneCollider *motion_collider;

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

    motion_collider = &town_motion_list;
    motion_collider->angle = owner->facing;
    update_record_overlap_node(motion_collider);
    if (has_attached_state_type_1_or_3(motion_collider) != 0) {
        owner->carried_object = 0;
        run_town_object_script(motion_collider->selected);

        object = &window_node_list_storage.task.header;
        object->update_callback(NODE_BODY(object), 0, 0);

        if (is_runtime_script_or_map_change_pending() != 0) {
            collider = &town_actor_control.collider;
            if (collider->contact_counts[CONTACT_MAX_Z] == 0 ||
                (slot_position = collider->slots[CONTACT_MAX_Z]->position)->velocity_x.v != 0 ||
                slot_position->velocity_y.v != 0 || slot_position->velocity_z.v != 0) {
                {
                    struct SVECTOR **slope_vector;

                    slope_vector = &position_query_scratch;
                    set_height_and_slope_velocity(position, query_capped_surface_height(position, slope_vector), slope_vector);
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
    s32 place_held_buttons;
    s32 held_buttons;
    s32 movement;
    s32 direction;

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
            place_held_buttons = work->controller.held;
            if (place_held_buttons & PAD_R1) {
                work->view.camera_rotation.parts.viewAngle -= 0x20;
                if (work->view.camera_rotation.parts.viewAngle < -0x1E0) {
                    work->view.camera_rotation.parts.viewAngle = -0x1E0;
                }
            } else if (place_held_buttons & PAD_L1) {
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
            movement /= WORLD_UNITS(1);
            held_buttons = work->controller.held;
            if (held_buttons & PAD_R1) {
                work->view.camera_rotation.parts.viewAngle -= 0x10 + movement;
            }
            if (held_buttons & PAD_L1) {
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
    direction = view_relative_angle_sector(player->display_facing);
    if (player->facing_sector != direction) {
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite,
                      player->direction_frames[direction],
                      sprite->frame_index, 0);
        player->facing_sector = direction;
    }

    {

        if (town_scene_effect_flips[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
    }
    update_overlap_origin_for_player_action(player, motion, sprite);
    step_actor_animation(sprite, 0);

    {
        ObjectPosition *reference_position = &town_position_reference_state;

        copy_object_position_and_velocity(reference_position, motion);
        if (camera_height_mode[0] == 0) {
            reference_position->z.v = 0;
            return;
        }
        if (camera_height_mode[0] == 2) {
            reference_position->z.v /= 2;
        }
    }
}

/*
 * to_camera_zero_00: Moves the camera angle toward zero by up to 16.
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
    s16 player_y = position->y.w.i;
    GameWork *game_work = &g_game_work;

    if (player_y < 0x200) {
        game_work->view.camera_rotation.parts.viewAngle = 0;
        return;
    }
    if (player_y < 0x300) {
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
