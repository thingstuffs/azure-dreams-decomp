#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "shared/game_state.h"
#include "slus/gp_d92c_owned.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/globals.h"
#include "dungeon/player/object/action_state.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_node.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
#include "sdk/libgte.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
struct ObjectPosition;
#include "shared/dungeon_actor_callbacks.h"
#include "shared/object_node.h"
#include "dungeon/system/random.h"
#include "slus/imports.h"
#include "shared/dir_step.h"

#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/item/state.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "engine/camera.h"
#include "engine/audio/data.h"
#include "engine/resource.h"

struct Dst;
struct Elem;

#include "dungeon/data.h"
#include "engine/texture.h"
#include "dungeon/player/input.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/item.h"
#include "slus.h"
#include "engine/graphics.h"
#include "dungeon/data.h"

#include "dungeon/player/button_latch_data.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state_ids.h"

/* Updates the actor, applies movement and input, and processes dungeon actor turns. */
void update_player_and_actor_turns(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 table_index;
    ActorRecord *root;
    GameWork *world_state;
    s32 repeat_pass;
    s32 updated_count;
    s32 pending_action;
    ActorActionHandler update_callback;
    ObjectNodeHeader *node;
    DungeonGlobalStatus *loop_status;
    s32 facing;
    s32 state_or_address;
    s16 floor_height;
    s32 flags_or_height;
    s32 height_limit;
    s32 height_or_callback;
    s32 turn_sign;
    s32 retry_address;
    ObjectPosition *callback_position;
    s32 companion_index;
    s8 room_index;
    u16 input_flags;
    u16 pass_flags;
    u16 loop_flags;
    u16 cleared_pass_flags;
    u16 final_flags;
    u16 turn_flags;
    u16 air_flags;
    u16 fall_flags;
    u16 phase_flags;
    u16 next_flags;
    s32 *companion_fraction;
    u32 actor_fraction;
    u32 actor_remainder;
    u32 companion_total;
    u32 companion_remainder;
    u8 actor_limit;
    u8 companion_limit;
    s32 pending_low;
    u8 action_id;
    u8 pending_high;
    s32 companion_points;
    ActorRecord *companion;
    ActorRecord *reset_actor;
    ActorRecord *linked_actor;
    ActorRecord *actor;
    GameView *world_object;
    s32 *companion_counters;
    ObjectNodeHeader *next_record;
    u8 *frames;
    SpriteSourceEntry **source_frames;

    world_state = &g_game_work;
    actor = &player->actor;
    world_object = &world_state->view;
    if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
        if ((dungeon_button_latch == 0) && (world_state->pressed_buttons != 0)) {
            dungeon_button_latch = 1;
            request_scene_dispatch_state(SCENE_TITLE);
            return;
        }
    }
    if ((dungeon_music_restart_pending != 0) && (dungeon_button_latch == 0) && (read_sound_mode_blocking_status(1) == 0)) {
        SD_Call(AUDIO_PLAY_SEQUENCE);
        dungeon_music_restart_pending = 0;
        scene_music_hold = 1;
    }
    if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
        DungeonCameraTargets *effect_data;
        s32 effect_angle;
        s32 angle_step;
        effect_data = &dungeon_camera_targets;
        effect_angle = effect_data->rotation.z;
        if (floor_generation_state.seed & 1) {
            angle_step = effect_angle + 8;
        } else {
            angle_step = effect_angle - 8;
        }
        effect_data->rotation.z = angle_step;
        g_game_work.view.slot[2].callback = 0;
        queue_view_slot(1);
        set_camera_targets(0, &dungeon_camera_targets.rotation, 2);
    }
    player->actor.action_count = FACING_DIRECTION(world_object->camera_rotation.parts.viewAngle);
    g_dungeon_status.flags &= 0xFFCF;
    if ((g_dungeon_status.activity_counts.word == previous_dungeon_activity_snapshot.activity_counts) && (g_dungeon_status.active_actor == previous_dungeon_activity_snapshot.active_actor)
        && (g_dungeon_status.pending_display_owner == previous_dungeon_activity_snapshot.pending_display_owner)
        && (g_dungeon_status.trap_counts.pending_trap_count == previous_dungeon_activity_snapshot.pending_trap_count) && !(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)
        && ((action_id = player->actor.action_id) != PLAYER_STATE_IDLE_POSE) && (action_id != PLAYER_STATE_FAMILIAR_COMMAND) && (action_id != PLAYER_STATE_ITEM_TARGET)
        && (dungeon_event_pending_flag == 0) && ((g_dungeon_status.active_actor != 0) || (g_dungeon_status.pending_display_owner != 0) || (g_dungeon_status.trap_counts.pending_trap_count != 0)
        || (g_dungeon_status.activity_counts.word != 0))) {
        stalled_activity_ticks += 1;
    } else {
        stalled_activity_ticks = 0;
    }
    copy_words_forward(&previous_dungeon_activity_snapshot, &g_dungeon_status.activity_counts.word, 4);
    if ((g_dungeon_status.active_actor == 0) && (g_dungeon_status.pending_display_owner == 0)) {
        input_flags = g_dungeon_status.flags;
        if (!(input_flags & TURN_PLAYER_STEP) && (g_dungeon_status.activity_counts.parts.pending_movement_count == 0)
            && (g_dungeon_status.trap_counts.pending_trap_count == 0) && !(dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING)
            && ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) && !(input_flags & (TURN_PASS_BUSY | TURN_TIMED_EFFECT_DUE | TURN_PLAYER_ATTACK | TURN_ACTORS_DUE | TURN_ACTORS_CHOOSE))) {
            if (check_floor_collapse_limits() != 0) {
                create_record_with_effect_callback();
            }
            turn_flags = g_dungeon_status.flags;
            if (turn_flags & TURN_COUNT_DUE) {
                g_dungeon_status.flags = (turn_flags & ~TURN_COUNT_DUE) | 0x20;
                tick_monster_spawn_timer();
                state_or_address = get_entity_effect_value(&actor->creature, STATUS_SPEED);
                turn_sign = state_or_address;
                state_or_address = 0x80;
                if (turn_sign <= 0) {
                    state_or_address = 0x100;
                    if (turn_sign < 0) {
                        state_or_address = 0x200;
                    }
                    g_dungeon_status.turn_scale = state_or_address;
                } else {
                    g_dungeon_status.turn_scale = state_or_address;
                }
                if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                    g_dungeon_status.turn_counter++;
                    actor_fraction = player_hp_regen_accumulator + actor->creature.max_hp;
                    player_hp_regen_accumulator = actor_fraction;
                    turn_sign = actor->creature.hp;
                    if (actor_fraction >= 0x101U) {
                        do {
                            actor_remainder = player_hp_regen_accumulator - 0x100;
                            player_hp_regen_accumulator = actor_remainder;
                            turn_sign += 1;
                        } while (actor_remainder >= 0x101U);
                    }
                    actor_limit = actor->creature.max_hp;
                    if (actor_limit < turn_sign) {
                        turn_sign = actor_limit;
                    }
                    actor->creature.hp = turn_sign;
                    companion_index = 1;
                    companion_counters = familiar_hp_regen_accumulators;
                    companion_fraction = &companion_counters[1];
                    while (companion_index >= 0) {
                        companion = player->actor.tail.player.familiars[companion_index];
                        if ((companion != 0) && (companion->creature.mp != 0)) {
                            companion_total = *companion_fraction + companion->creature.max_hp;
                            *companion_fraction = companion_total;
                            companion_points = companion->creature.hp;
                            if (companion_total >= 0x101U) {
                                do {
                                    companion_remainder = *companion_fraction - 0x100;
                                    *companion_fraction = companion_remainder;
                                    companion_points += 1;
                                } while (companion_remainder >= 0x101U);
                            }
                            companion_limit = companion->creature.max_hp;
                            if (companion_limit < companion_points) {
                                companion_points = companion_limit;
                            }
                            companion->creature.hp = companion_points;
                        }
                        companion_fraction -= 1;
                        companion_index -= 1;
                    }
                }
                if (actor->creature.state_flags & ACTOR_CURSED) {
                    actor->creature.luck = (rsin((s16)player->luck_phase++) >> 8) + 0x30;
                } else {
                    actor->creature.luck = (rsin((s16)player->luck_phase++) >> 7) + 0x40;
                }
                player->turn_random = generate_random_value() & 0xFFFF;
                if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                    player->floor_turns++;
                }
                advance_status_timers(actor);
                if (player->actor.action_callback.player_handler == update_actor_commands_and_facing) {

                    if (get_entity_effect_value(&actor->creature, STATUS_FROG) == 0) {

                        player->actor.action_callback.player_handler = handle_player_input;
                        g_dungeon_status.flags |= TURN_INPUT_HELD;
                    }

                } else if (player->actor.action_callback.player_handler == handle_player_input) {
                    if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
                        player->actor.action_callback.player_handler = update_actor_commands_and_facing;
                        g_dungeon_status.flags |= TURN_INPUT_HELD;
                    }
                }
            }

            g_dungeon_status.flags &= ~(TURN_ACTORS_DONE | TURN_INPUT_HELD);
            actor->creature.property_flags &= ~(ACTOR_CONFUSION_ROLLED | ACTOR_ABILITY_ROLLED | ACTOR_ONCE_PER_TURN_DONE);
        } else {
            g_dungeon_status.flags |= TURN_INPUT_HELD;
        }
    } else {
        g_dungeon_status.flags |= TURN_INPUT_HELD;
    }
    if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
        if ((player->actor.action_id != PLAYER_STATE_IDLE_POSE) && (dungeon_event_pending_flag == 0)
            && (stalled_activity_ticks >= 0x385U)) {
            reset_actor = dungeon_player_actor;
            stalled_activity_ticks = 0;
            do {
                *(s16 *)&reset_actor->creature.turn_fraction = 0;
                reset_actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                reset_actor = NODE_BODY(reset_actor->creature.next_actor_header);
            } while (reset_actor != dungeon_player_actor);
            g_dungeon_status.activity_counts.parts.pending_movement_count = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count = 0;
            g_dungeon_status.trap_counts.pending_trap_count = 0;
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.pending_display_owner = 0;
            g_dungeon_status.flags = 0;
        }
        if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) && (!(g_dungeon_status.flags & TURN_INPUT_HELD)
            || (dungeon_floor_flags & FLOOR_CAMERA_REFRESH) || (player->actor.action_id == PLAYER_STATE_IDLE_POSE))) {
            dungeon_floor_flags &= ~FLOOR_CAMERA_REFRESH;
            if (start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, dungeon_camera_targets.depth) != 0) {
                g_game_work.view.slot[2].callback = 0;
                queue_view_slot(1);
                set_camera_targets(0, &dungeon_camera_targets.rotation, 2);
            } else {
                camera_transition_timer = 0;
            }
        }
    }
    if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            advance_sprite_animation_and_textures(sprite);
        } else {
            step_actor_animation(sprite, 1);
        }
    } else {
        sprite->flags |= SPRITE_ANIM_DONE;
    }
    update_callback = player->actor.action_callback.handler;
    if (update_callback != 0) {
        update_callback(&player->actor, position, sprite, actor);
    }
    player_action_handlers[player->actor.action_id](&player->actor, position, sprite, actor);
    facing = VIEW_DIRECTION(actor->creature.facing);
    /*
     * BUG: egg heating clears the mirror bit while updating the cached direction. After canceling, walking in
     * that same direction skips restoring the bit, so Koh walks backward. Refresh it when heating ends too.
     * Found and documented by the Azure Dreams community
     * (adrando.com/guide/bugs.html).
     */
    if (player->actor.sprite_direction != facing) {
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            source_frames = sprite->frameTable;
            select_record_entry_and_value(sprite, source_frames[facing],
                sprite->frame_index);
        } else {
            frames = sprite->frameTable;
            texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite, frames[facing],
                sprite->frame_index, 1);
        }
        player->actor.sprite_direction = facing;
        if ((player->actor.action_id != PLAYER_STATE_HATCH_EGG) && (dir_sprite_flag[facing] != 0)) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
    }
    room_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_index;
    table_index = room_index;
    if (table_index >= 0) {
        dungeon_rooms[table_index].flags |= 1;
    }
    apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    if (!(actor->creature.property_flags & ACTOR_MOTION_HELD)) {
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        if (!(player->actor.action_state_flags & ACTION_NO_GRAVITY)) {
            position->velocity_z.v += player->actor.fall_ticks * FALL_SPEED_PER_TICK;
            player->actor.fall_ticks++;
        }
        player->actor.height_offset.value += position->velocity_z.v;
        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            if ((player->actor.height_offset.parts.high + actor->creature.ground_height) >= floor_height) {
                if ((player->actor.action_state_flags & ACTION_NO_LANDING) || (position->velocity_z.v < 0)) {
                    player->actor.action_work.player.input_flags &= ~PLAYER_ON_GROUND;
                } else {
                    player->actor.height_offset.value = 0;
                    position->velocity_z.v = 0;
                    player->actor.fall_ticks = 0;
                    if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
                        if (!(dungeon_floor_flags & FLOOR_NO_LANDING_SOUND)) {
                            play_sound_if_enabled(0x508);
                        }
                        spawn_ground_burst_for_tile(position);
                    }
                    player->actor.action_work.player.input_flags |= PLAYER_ON_GROUND;
                }
                player->actor.action_work.player.input_flags &= ~PLAYER_AIRBORNE;
            } else {
                air_flags = player->actor.action_work.player.input_flags;
                if (air_flags & PLAYER_AIRBORNE) {
                    player->actor.action_work.player.input_flags = air_flags & ~PLAYER_ON_GROUND;
                }
                player->actor.action_work.player.input_flags |= PLAYER_AIRBORNE;
            }
            flags_or_height = actor->creature.state_flags;
            if (flags_or_height & ACTOR_REFRESH_GROUND) {

                state_or_address = flags_or_height & ~ACTOR_REFRESH_GROUND;
                height_or_callback = (u16)actor->creature.ground_height;
                actor->creature.state_flags = state_or_address;
                height_limit = (u16)actor->creature.ground_height;
                height_limit -= 0x20;
                height_limit <<= 16;
                height_limit >>= 16;
                actor->creature.action_param = height_or_callback;
                flags_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                    tile_center(sprite->tile_y), height_limit);
                player->actor.height_offset.parts.high += actor->creature.ground_height - flags_or_height;
                actor->creature.ground_height = flags_or_height;
                if (g_dungeon_status.flags & TURN_FAST) {
                    player->actor.height_offset.value = 0;
                    position->velocity_z.v = 0;
                    player->actor.fall_ticks = 0;
                    player->actor.action_work.player.input_flags |= PLAYER_ON_GROUND;
                }
            }
        } else {
            fall_flags = player->actor.action_work.player.input_flags;
            if (fall_flags & PLAYER_AIRBORNE) {
                player->actor.action_work.player.input_flags = fall_flags & ~PLAYER_ON_GROUND;
            }
            player->actor.action_work.player.input_flags |= PLAYER_AIRBORNE;
        }
        position->z.w.i = actor->creature.ground_height + player->actor.height_offset.parts.high;
    }
    update_dungeon_camera_from_pad(&player->actor, position, sprite, actor);
    if (!(actor->creature.property_flags & ACTOR_MOTION_HELD)) {
        if ((player_last_tile_x != sprite->tile_x)
            || (player_last_tile_y != sprite->tile_y)) {
            update_packed_map_levels();
            if (has_pending_actor_or_turn_action(0) == 0) {
                if (get_floor_marker_kind_at_tile(sprite->tile_x,
                    sprite->tile_y) != 0) {
                    player->actor.action_work.player.input_flags |= PLAYER_ON_MENU_TILE;
                } else {
                    player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
                }
            }
        }
        linked_actor = find_eligible_actor_at_tile_and_height(actor, sprite->tile_x,
            sprite->tile_y, actor->creature.ground_height);
        if (linked_actor != 0) {
            move_actor_after_in_turn_order(linked_actor, primary_actor_record);
            linked_actor->creature.state_flags &= ~ACTOR_TURN_ORDER_DONE;
        }
        player_last_tile_x = sprite->tile_x;
        player_last_tile_y = sprite->tile_y;
    }
    linked_actor = NODE_BODY(actor->creature.next_actor_header);
    root = actor;
    if (linked_actor != actor) {
        do {
            (NODE_HEADER(linked_actor)->sprite)->flags &= ~SPRITE_UPDATED_THIS_FRAME;
            linked_actor = NODE_BODY(linked_actor->creature.next_actor_header);
        } while (linked_actor != root);
    }
    if (g_dungeon_status.flags & TURN_ACTORS_DUE) {
        if (has_pending_actor_or_turn_action(0) == 0) {
            if (g_dungeon_status.activity_counts.parts.pending_movement_count == 0) {
                if (g_dungeon_status.trap_counts.pending_trap_count == 0) {
                    g_dungeon_status.flags = (g_dungeon_status.flags & ~TURN_ACTORS_DUE) | TURN_ACTORS_CHOOSE;
                }
            }
        }
    }
    phase_flags = g_dungeon_status.flags;
    if (!(phase_flags & TURN_PLAYER_ATTACK)) {
        if (phase_flags & TURN_ACTORS_CHOOSE) {
            if (has_pending_actor_or_turn_action(0) == 0) {
                linked_actor = NODE_BODY(actor->creature.next_actor_header);
                root = actor;
                if (linked_actor != actor) {
                    do {
                        linked_actor->creature.action_param = linked_actor->creature.ground_height;
                        linked_actor->creature.movement_facing = linked_actor->creature.facing;
                        linked_actor = NODE_BODY(linked_actor->creature.next_actor_header);
                    } while (linked_actor != root);
                }
                root = actor;
                do {
                    node = actor->creature.next_actor_header;
                    linked_actor = NODE_BODY(node);
                    companion_index = 0;
                    if (linked_actor != actor) {
                        do {
                            retry_address = (s32)node->update_callback;
                            actor_update_node_cursor = linked_actor->creature.next_actor_header;
                            if (retry_address > 0) {
                                retry_address |= 0x80000000;
                                ((void (*)(void *, ObjectPosition *, SpriteFrameState *)) retry_address)(NODE_BODY(node),
                                    node->position, node->sprite);
                                if (!(node->flags & NODE_REMOVE)
                                    && ((s8)linked_actor->creature.movement_queue_state < 0)
                                    && (linked_actor->creature.pending_turn_updates != 0)) {
                                    companion_index += 1;
                                }
                            }
                            node = actor_update_node_cursor;
                            linked_actor = NODE_BODY(node);
                        } while (linked_actor != root);
                    }
                } while (companion_index != 0);
                linked_actor = NODE_BODY(actor->creature.next_actor_header);
                root = actor;
                if (linked_actor != actor) {
                    do {
                        rotate_actor_movement_queue(NODE_HEADER(linked_actor)->sprite, linked_actor);
                        linked_actor = NODE_BODY(linked_actor->creature.next_actor_header);
                    } while (linked_actor != root);
                }
                g_dungeon_status.flags = (g_dungeon_status.flags & ~TURN_ACTORS_CHOOSE) | TURN_ACTORS_MOVE;
            } else {
                g_dungeon_status.flags &= ~TURN_ACTORS_CHOOSE;
                linked_actor = NODE_BODY(actor->creature.next_actor_header);
                if (linked_actor != actor) {
                    do {
                        node = NODE_HEADER(linked_actor);
                        height_or_callback = (s32)node->update_callback;
                        actor_update_node_cursor = linked_actor->creature.next_actor_header;
                        if (height_or_callback > 0) {
                            height_or_callback |= 0x80000000;
                            ((void (*)(void *, ObjectPosition *, SpriteFrameState *)) height_or_callback)(linked_actor,
                                node->position, node->sprite);
                        }
                        linked_actor = NODE_BODY(actor_update_node_cursor);
                    } while (linked_actor != actor);
                }
                g_dungeon_status.flags |= TURN_ACTORS_CHOOSE;
            }
        }
    }
    companion_index = 0;
    if (DISPLAY_OWNER_IS_DONE(g_dungeon_status.pending_display_owner)) {
        g_dungeon_status.pending_display_owner = 0;
    }
    repeat_pass = 0;
    next_flags = g_dungeon_status.flags | TURN_PASS_BUSY;
    loop_status = &g_dungeon_status;
    loop_status->flags = next_flags;
    for (;;) {
        if ((dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING) && (has_pending_actor_or_turn_action(0) == 0)) {
            actor = dungeon_player_actor;
apply_pending_points:
            pending_high = actor->creature.pending_experience_high;
            pending_low = (u8)actor->creature.pending_experience_low;
            actor->creature.pending_experience_low = 0;
            actor->creature.pending_experience_high = 0;
            actor->creature.experience = (actor->creature.experience + ((pending_high << 8) | pending_low));
            if (can_entity_gain_level(actor) != 0) {
                goto store_pending_actor;
            }
            actor = NODE_BODY(actor->creature.next_actor_header);
            if (actor != dungeon_player_actor) {
                goto apply_pending_points;
            }
            dungeon_floor_flags &= ~FLOOR_LEVEL_UP_PENDING;
        }
begin_linked_pass:
        root = dungeon_player_actor;
        node = root->creature.next_actor_header;
        actor = NODE_BODY(node);
        updated_count = 0;
        if (actor != root) {
            do {
                next_record = actor->creature.next_actor_header;
                actor_update_node_cursor = next_record;
                if (((repeat_pass == 0) || (actor->creature.pending_turn_updates != 0)
                    || (loop_status->trap_counts.pending_trap_count != 0)) && ((s32)node->update_callback > 0)) {
                    pending_action = has_pending_actor_or_turn_action(0);
                    if (loop_status->trap_counts.pending_trap_count != 0) {
                        if (pending_action == 0) {
                            ActorNode *actor_node = (ActorNode *)node;

                            if (actor_node->body.action_id == ACTOR_STATE_FLOOR_TRAP
                                && actor_node->body.action_phase == ACTOR_FLOOR_TRAP_SPRING) {
                                loop_status->active_actor =  NODE_BODY(node);
                            } else {
                                node = actor_update_node_cursor;
                                actor = NODE_BODY(node);
                                continue;
                            }
                        }
                    }
                    callback_position = node->position;
                    height_or_callback = (s32)node->update_callback | NODE_CALLBACK_RUNS;
                    ((void (*)(void *, ObjectPosition *, SpriteFrameState *)) height_or_callback)(NODE_BODY(node), callback_position,
                        node->sprite);
                    if (node->flags & NODE_REMOVE) {
                        break;
                    }
                    if (actor->creature.pending_turn_updates != 0) {
                        updated_count++;
                    }
                    if ((pending_action != 0) && (has_pending_actor_or_turn_action(0) == 0)) {
                        break;
                    }
                }
                node = actor_update_node_cursor;
                actor = NODE_BODY(node);
            } while (actor != root);
        }
        loop_flags = loop_status->flags;
        if (loop_flags & TURN_ACTORS_MOVE) {
            if (loop_status->activity_counts.parts.pending_movement_count == 0) {
                if (loop_status->movement_frames_left == 0) {
                    loop_status->flags = (loop_flags & ~(TURN_ACTORS_MOVE | TURN_PLAYER_STEP)) | TURN_ACTORS_DONE;
                    if (updated_count != 0) {
                        repeat_pass = 1;
                        continue;
                    }
                    goto check_pass_completion;
store_pending_actor:
                    loop_status->active_actor = actor;
                    goto begin_linked_pass;
                }
                return;
            }
        } else {
            if (loop_flags & TURN_PLAYER_ATTACK) {
                if (!(loop_flags & TURN_ACTORS_DUE)) {
                    if ((has_pending_actor_or_turn_action(0) == 0) && (is_dungeon_action_blocked() == 0)) {
                        if (companion_index == 0) {
                            companion_index = 1;
                            continue;
                        }
                        pass_flags = loop_status->flags;
                        cleared_pass_flags = pass_flags & ~TURN_PLAYER_ATTACK;
                        loop_status->flags = cleared_pass_flags;
                        if (!(pass_flags & TURN_ACTORS_DONE)) {
                            loop_status->flags = cleared_pass_flags | TURN_ACTORS_DUE;
                            if (check_fast_turn_allowed() != 0) {
                                loop_status->flags |= TURN_FAST;
                                return;
                            }
                        }
                        return;
                    }
                }
            }
        }
check_pass_completion:
        if ((actor == dungeon_player_actor) && (updated_count == 0)) {
            loop_status->flags &= ~TURN_PASS_BUSY;
        }
        final_flags = loop_status->flags;
        if (!(final_flags & TURN_FAST) || (loop_status->active_actor != 0)
            || (loop_status->pending_display_owner != 0) || ((s16)loop_status->activity_counts.parts.pending_action_count != 0)
            || (loop_status->activity_counts.parts.pending_movement_count == 0)) {
            return;
        }
        next_flags = final_flags & ~TURN_PLAYER_STEP;
        loop_status->flags = next_flags;
    }
}
