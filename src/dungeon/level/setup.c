/* Dungeon entry state, floor setup, player initialization, and opening camera movement. */
#include "script_symbols.h"
#include "shared/monster_ids.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/level/tile.h"
#include "dungeon/system.h"
#include "dungeon/player/familiar_record_entry.h"
#include "dungeon/player/held_item_kind_data.h"
#include "shared/game_state.h"
#include "shared/gpu_packets.h"
#include "shared/saved_view_vectors.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "shared/dungeon_floor.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/monster_resource_slots.h"
#include "dungeon/menu/state.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "engine/scene/command_words.h"
#include "engine/message/controller.h"
#include "engine/message/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "shared/action_log_codes.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/setup.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/level.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "engine/resource.h"
#include "engine/runtime.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Writes opposing (x, y, x) and (-x, -y, -x) light vectors and clears the third vector. */
static __inline__ void set_light_vectors(GameView *view_state, s16 x, s16 y) {
    view_state->light_matrix.m[0][0] = x;
    view_state->light_matrix.m[0][1] = y;
    view_state->light_matrix.m[0][2] = x;
    view_state->light_matrix.m[1][0] = -x;
    view_state->light_matrix.m[1][1] = -y;
    view_state->light_matrix.m[1][2] = -x;
    view_state->light_matrix.m[2][0] = 0;
    view_state->light_matrix.m[2][1] = 0;
    view_state->light_matrix.m[2][2] = 0;
}

/* Initialize projection, lighting, colors, and view bounds. */
void init_dungeon_view(void) {
    GameWork *render_data = &g_game_work;
    GameView *render_state = &render_data->view;
    MATRIX *light_matrix;

    render_state->projection_distance = 512;
    SetGeomScreen(512);

    render_state->far_color_r = 0;
    render_state->far_color_g = 0;
    render_state->far_color_b = 0;
    SetFarColor(0, 0, 0);

    render_state->color_matrix.m[0][0] = 0x200;
    render_state->color_matrix.m[1][0] = 0x200;
    render_state->color_matrix.m[2][0] = 0x200;
    render_state->color_matrix.m[0][1] = -0x100;
    render_state->color_matrix.m[1][1] = -0x100;
    render_state->color_matrix.m[2][1] = -0x100;
    render_state->color_matrix.m[0][2] = 0;
    render_state->color_matrix.m[1][2] = 0;
    render_state->color_matrix.m[2][2] = 0;
    SetColorMatrix(&render_data->view.color_matrix);

    light_matrix = &render_data->view.light_matrix;
    set_light_vectors(render_state, -0x800, 0x800);
    SetLightMatrix(light_matrix);

    render_state->fog_far = 0x1000;
    SetFogFar(0x1000, render_state->projection_distance);
    SetBackColor(0xA0, 0xA0, 0xA0);

    upper_draw_context[0].draw.r0 = 0;
    upper_draw_context[0].draw.g0 = 0;
    upper_draw_context[0].draw.b0 = 0;
    (&upper_draw_context[1].draw)->r0 = 0;
    (&upper_draw_context[1].draw)->g0 = 0;
    (&upper_draw_context[1].draw)->b0 = 0;
    SetGeomOffset(160, 120);

    render_data->view.clip_x = -188;
    render_data->view.clip_y = -136;
    render_data->view.clip_width = 370;
    render_data->view.clip_height = 410;
    g_dungeon_status.monster_spawn_table = monster_spawn_records;
}

/* Initial MapGrid.shiftX and shiftY before an optional fixed layout overrides them. */
#define DUNGEON_INITIAL_GRID_SHIFT 6 /* Use a width and height of 64 cells for the initial map */

/* Sets map dimensions and cell storage, generates the floor, and resets camera transition state. */
void init_map_and_build_dungeon_floor(void) {
    u32 color_command = COLOR_NEUTRAL_FT4;
    GameWork *game_work = &g_game_work;
    MapGrid *map = &game_work->map;
    u16 tile_mask = 0x3F;
    u32 shift_y;

    map->shiftX = DUNGEON_INITIAL_GRID_SHIFT;
    map->maskX = tile_mask;
    shift_y = DUNGEON_INITIAL_GRID_SHIFT;
    map->shiftY = shift_y;
    map->spanX = 384;
    map->spanY = 384;
    map->maskY = tile_mask;
    game_work->view.tint.word = color_command;
    map->cells = generation_cells;
    build_dungeon_floor();
    dungeon_music_restart_pending = 0;
    camera_transition_timer = 0;
    set_text_glyph_pair_table(text_glyph_pairs);
}

/* Size of dungeon_ground_items in bytes. */
#define GROUND_ITEM_POOL_BYTES 0x100 /* Clear every item record on the ground when resetting the floor */

/* Clears floor items and dungeon activity state, records floor progress, and loads shared sprite assets. */
void reset_dungeon_runtime_state(void) {
    DungeonFloorGenerationState *progress_stats;
    s32 *turn_words;

    bzero((dungeon_ground_items), GROUND_ITEM_POOL_BYTES);
    bzero(dungeon_ground_item_positions, sizeof(dungeon_ground_item_positions));
    g_dungeon_status.activity_counts.parts.pending_movement_count = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count = 0;
    g_dungeon_status.trap_counts.pending_trap_count = 0;
    g_dungeon_status.active_actor = NULL;
    g_dungeon_status.pending_display_owner = NULL;
    g_dungeon_status.turn_scale = 0x100;
    g_dungeon_status.flags = 0;
    g_dungeon_status.monster_count = 0;
    g_dungeon_status.movement_frames_left = 0;
    pending_marked_actor_count = 0;
    entity_resource_read_complete = 0;
    dungeon_floor_flags = 0;
    pickup_event_latch = 0;
    temporary_actor_count = 0;
    dungeon_event_pending_flag = 0;
    sprite_resource_image_buffer = &dungeon_resource_buffer.sheet;
    player_hp_regen_accumulator = 0;
    turn_words = &player_hp_regen_accumulator;
    turn_words[1] = 0;
    turn_words[2] = 0;
    view_outline_snap_pending = 1;
    scripted_boundary_active = 0;
    if (current_scene != SCENE_DUNGEON_RESUME) {
        progress_stats = &floor_generation_state;
        if (progress_stats->floor_number >= FLOOR_PROGRESS_LIMIT) {
            progress_stats->floor_number = FLOOR_PROGRESS_MAX;
        }
        if ((u32)deepest_floor_alias < (u32)progress_stats->floor_number) {
            deepest_floor_alias = progress_stats->floor_number;
        }
    }
    /* The signed latch is sprite_bundle_loaded. Its direct symbol changes the page load. */
    if (sprite_bundle_loaded == 0) {
        file_load_com(&dungeon_setup_file_entry_0);
        file_load_com(&dungeon_setup_file_entry_1);
        file_load_com(&dungeon_setup_file_entry_2);
        file_load_com(&dungeon_setup_file_entry_3);
        file_load_com(&dungeon_setup_file_entry_4);
        file_load_com(&dungeon_setup_file_entry_5);
        loaded_sprite_bundle_attributes = load_dungeon_sprite_bundle();
        sprite_bundle_loaded = 1;
    }
}

/* Disc location and sector stride of demo floor snapshots. */
enum DemoFloorDiscLayout {
    DEMO_FLOOR_SECTORS = 0xC, /* Read this many sectors and advance by the same amount for each demo floor */
    DEMO_FLOOR_FIRST_SECTOR = 0x399D, /* The first demo floor snapshot starts here */
};

/* Size of the live familiar record storage in bytes. */
#define FAMILIAR_STORAGE_BYTES 0xAF0 /* Clear all live familiar records when initializing a run */

/*
 * Sets up the dungeon run: a new one starts on floor 1 with new random seeds, a restore or playback takes the saved
 * floor. A demo entry also reads its floor from disc.
 */
void init_dungeon_floor_state(void) {
    CdReadCommand floor_request;
    s32 entry_index;
    RuntimeDispatchState *dungeon_state;
    GameState *globals;

    init_monster_resource_cache_slots();
    clear_monster_resource_cache_ids();
    bzero(familiar_record_storage, FAMILIAR_STORAGE_BYTES);
    selected_item_record_alias.request = MENU_REQUEST_NONE;
    g_dungeon_status.turn_counter = 0;
    scene_music_hold = SCENE_MUSIC_FREE;
    /* BYTES: the flag word keeps its own name; read as GAME_STATE->log.head.flags it shares the address load with the floor read below. */
    if ((system_update_flags & (LOG_RESTORE | LOG_PLAYBACK)) == 0) {
        current_dungeon_floor = 1;
        GAME_STATE->tower_entry_count++;
        init_koh_properties_and_entry_tables();
        clear_item_data_slot_keys();
    } else {
        current_dungeon_floor = GAME_STATE->dungeon_floor;
    }
    globals = GAME_STATE;
    if (sprite_bundle_loaded == 0) {
        loaded_sprite_bundle_attributes = load_dungeon_sprite_bundle();
        sprite_bundle_loaded = 1;
    }
    if ((globals->log.head.flags & (LOG_RESTORE | LOG_PLAYBACK)) == 0) {
        globals->dungeon_seed = rand();
        globals->egg_counter_saved = rand() & DROP_COUNTER_SEED_MASK;
        globals->fruit_counter_saved = rand() & DROP_COUNTER_SEED_MASK;
        mark_category_items(globals->dungeon_mode_state);
    }
    shuffle_item_data_within_categories();
    dungeon_state = &runtime_dispatch_state;
    if (dungeon_state->current_entry >= SCENE_DEMO_FLOOR_1) {
        entry_index = dungeon_state->current_entry - SCENE_DEMO_FLOOR_1;
        request_scene_dispatch_state(SCENE_DUNGEON_FLOOR);
        pack_tagged_resource_descriptor(DEMO_FLOOR_SECTORS, GAME_STATE, &floor_request,
                                        (entry_index * DEMO_FLOOR_SECTORS) + DEMO_FLOOR_FIRST_SECTOR);
        Control_CD(CdlReadN, &floor_request, NULL);
        drain_cd_command_queue();
        demo_floor_value = 900;
        globals->log.head.flags |= LOG_DEMO_FLOOR | LOG_PLAYBACK;
    } else {
        request_scene_dispatch_state(SCENE_DUNGEON_FLOOR);
        demo_floor_value = 0;
    }
    restore_action_log_data_pointer();
    invalidate_monster_status_cache();
    dungeon_button_latch = 0;
}

/* Initial cached sprite_direction of the dungeon player. */
#define SPRITE_DIRECTION_UNSET (-1) /* Force the first view direction to select its sprite frames */

/* Word count cleared for the dungeon player scene node. */
/* Clear the player node and its body before binding the external position and sprite */
#define PLAYER_SCENE_NODE_WORDS 0x53

/* Creates the player at a chosen tile, restores inventory and familiars, and sets up sprites and camera. */
void spawn_dungeon_player_and_init_camera(void) {
    u8 setup_x;
    u8 setup_y;
    s32 clear_flag_mask;
    u32 tile_y;
    s32 tile_x;
    s16 *pitch_presets;
    u8 pos_x;
    u8 pos_y;
    u16 neighbor_flags;
    ObjectNodeHeader *allocation;
    ObjectPosition *reference_position;
    ObjectPosition *position;
    ObjectPosition *position_alias;
    SpriteFrameState *sprite;
    PlayerRecord *player;
    ActorRecord *entity;
    RuntimeDispatchState *dispatch;
    u8 spawn_height_byte;
    s16 height;
    s16 *delta_x;
    u16 input_flags;
    s16 *delta_y;
    s32 height_byte_delta;
    s32 entry_index;
    GameState *game;
    s32 offset_index;
    s32 sample_x;
    s32 sample_y;
    struct SpriteBundle **sprite_bundle;
    GameWork *game_work;
    u8 slot_state;
    u16 camera_pitch;
    s32 camera_depth;
    DungeonCameraTargets *camera_targets;
    DungeonGlobalStatus *dungeon_status;
    s16 *bind_angle;
    u16 log_flags;
    s32 object_color;
    u16 turn_flags;

    game_work = &g_game_work;
    random_pickup_enabled = 1;
    allocation = init_scene_object_in_buffer(0, &scene_object_list_anchor, PLAYER_SCENE_NODE_WORDS);
    allocation->update_callback = update_player_and_actor_turns;
    register_node(allocation, project_sprite_chain);
    reference_position = &view_reference_entity;
    allocation->position = reference_position;
    position = reference_position;
    zero_words(position, OBJECT_POSITION_WORDS);
    sprite = &reference_tile_object;
    allocation->sprite = sprite;
    zero_words(sprite, SPRITE_FRAME_STATE_WORDS);
    primary_actor_record = &(player = NODE_BODY(allocation))->actor;
    dungeon_player_actor = player;
    player->actor.creature.species = MONSTER_PLAYER;
    entity = &player->actor;
    dispatch = &runtime_dispatch_state;

    do {
        if (!(dispatch->entry_flags & DUNGEON_ENTRY_USE_SPAWN_TILE)) {
retry_position:
            do {
            } while (select_dungeon_spawn_tile(&pos_x, &pos_y) < 0);
            if (GAME_STATE->dungeon_mode_state != DUNGEON_MODE_STORY ||
                test_resident_bit(F_veldil_dungeon_deatta) != 0 ||
                current_dungeon_floor != BELDO_ENCOUNTER_FLOOR) {
                position_alias = position;
                break;
            }
            spawn_height_byte = sample_terrain_surface_height(tile_center(pos_x), tile_center(pos_y), TERRAIN_FROM_TOP);
            delta_x = dir_step_x;
            delta_y = dir_step_y;
            for (entry_index = -1; entry_index < 2; entry_index++) {
                u8 spawn_tile_y;

                get_offset_map_cell_value_and_flags(pos_x, pos_y, entry_index, &neighbor_flags);
                if (neighbor_flags & TILE_BLOCKED) {
                    goto retry_position;
                }
                offset_index = entry_index & DIRECTION_MASK;
                spawn_tile_y = pos_y;
                sample_x = tile_center(pos_x) + (delta_x[offset_index] << TILE_SHIFT);
                sample_y = tile_center(spawn_tile_y) + (delta_y[offset_index] << TILE_SHIFT);
                height = sample_terrain_surface_height(sample_x, sample_y, TERRAIN_FROM_TOP);
                height_byte_delta = (height & 0xFF) - spawn_height_byte;
                if (height_byte_delta < 0) {
                    height_byte_delta = -height_byte_delta;
                }
                if (height_byte_delta >= HEIGHT_STEP_LIMIT) {
                    goto retry_position;
                }
            }
        } else {
            pos_x = dispatch->spawn_x;
            pos_y = dispatch->spawn_y;
        }
        position_alias = position;
    } while (0);

    entry_index = 7;

    setup_x = pos_x;
    setup_y = pos_y;
    sprite->tile_x = setup_x;
    sprite->tile_y = setup_y;
    set_record_integer_tile_center(position_alias, setup_x, setup_y);
    set_tile_flags_or_count_occupant(pos_x, pos_y, TILE_PLAYER_SIDE_COUNT_MASK);
    height = sample_terrain_surface_height(position->x.w.i, position->y.w.i, TERRAIN_FROM_TOP);
    position->z.w.i = height;
    entity->creature.action_param = entity->creature.ground_height = height;
    input_flags = player->actor.action_work.player.input_flags;
    sprite->color.word = COLOR_NEUTRAL_FT4;
    player->actor.action_work.player.input_flags = input_flags | PLAYER_ON_GROUND;
    sprite_bundle = loaded_sprite_bundle_attributes;
    entity->creature.next_actor_header = allocation;
    entity->creature.previous_actor_header = allocation;
    sprite->scale_x = sprite->scale_y = ONE;
    sprite->animation_resource = sprite_bundle;
    restore_inventory_and_familiars(player, entity, pos_x, pos_y);

    entity->creature.property_flags &= ~ACTOR_MOTION_HELD;
    do {
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(
            sprite, player_attack_frame_groups[entry_index], 0, 0);
        equipped_actor_sprite_sources[entry_index] = sprite->source;
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(
            sprite, player_unarmed_attack_frames[entry_index], 0, 0);
        unequipped_actor_sprite_sources[entry_index] = sprite->source;
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(
            sprite, player_attack_followup_frames[entry_index], 0, 0);
        attack_followup_actor_sprite_sources[entry_index] = sprite->source;
        entry_index--;
    } while (entry_index >= 0);
    actor_direction_sprites = unequipped_actor_sprite_sources;

    if (get_entity_effect_value(&entity->creature, STATUS_FROG) != 0) {
        sprite->frameTable = player_frog_direction_frames;
        select_record_entry_and_value(sprite,
                                      player_frog_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
                                      0);
    } else {
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite, 0xB0, 0, 1);
        sprite->frameTable = player_wait_frames;
    }
    bind_angle = &player->actor.creature.facing;
    player->actor.sprite_direction = SPRITE_DIRECTION_UNSET;
    player->floor_turns = 0;
    entity->creature.facing =
        ANGLE_QUARTER_TURN - ((g_game_work.view.camera_rotation.parts.viewAngle + ANGLE_STEP / 2) & ANGLE_OCTANT_MASK);
    create_tracked_effect(&scene_object_list_anchor, TRACKED_SHADOW_PLAYER, &sprite->frameTable, bind_angle);

    clear_flag_mask = ~ACTOR_CARRYING;
    player->actor.action_id = ACTOR_STATE_NONE;
    entity->creature.state_flags &= clear_flag_mask;
    restore_player_control_callback(&player->actor, entity);
    sprite->flags |= SPRITE_OFFSCREEN;
    for (entry_index = 0; entry_index < 2; entry_index++) {
        slot_state = GAME_STATE->familiar_slot_state[entry_index];
        player->familiar_slot_state[entry_index] = slot_state;
        if (slot_state == COLLAR_HELD_BY_PULUNPA) {
            player->familiar_slot_state[entry_index] = COLLAR_AVAILABLE;
        }
    }

    object_color = COLOR_NEUTRAL_FT4;
    game = GAME_STATE;
    player->actor.action_work.player.input_flags |= PLAYER_ON_GROUND;
    entity->creature.property_flags |= ACTOR_PARTY_MEMBER;
    __builtin_memcpy(entity->creature.name, GAME_STATE->player_name, sizeof(entity->creature.name));
    entity->creature.pending_experience_low = 0;
    entity->creature.pending_experience_high = 0;
    player->object_color_words[0] = object_color;
    player->object_color_words[1] = object_color;

    pitch_presets = camera_pitch_presets;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    camera_pitch = pitch_presets[game->camera_pitch_index];
    dungeon_status = &g_dungeon_status;
    game_work->view.camera_rotation.parts.camera_rotation_x = camera_pitch;
    dungeon_camera_targets.rotation.x = camera_pitch;
    camera_depth = (u16)camera_depth_presets[game->camera_depth_index];
    camera_targets = &dungeon_camera_targets;
    camera_targets->rotation.z = 0;
    camera_targets->rotation.y = game_work->view.camera_rotation.parts.camera_rotation_y;
    dungeon_menu_action_state.open = NULL;
    turn_flags = dungeon_status->flags;
    dungeon_menu_action_state.owner = allocation;
    dungeon_menu_action_state.argument = 0;
    turn_flags |= TURN_COUNT_DUE;
    dungeon_status->flags = turn_flags;
    camera_targets->depth = camera_depth;
    sprite->room_index =
        find_active_room_at_tile(tile_x, tile_y);
    player->actor.route_room = ROUTE_ROOM_PLAYER;
    rebuild_packed_tile_heights();

    CLEAR_ITEM_ENTRY(&saved_held_item);
    CLEAR_ITEM_ENTRY(&held_item_record);
    CLEAR_ITEM_ENTRY(&temporary_item_record);
    start_camera_approach_from_random_angle(position, camera_targets->depth);
    log_flags = game->log.head.flags;
    runtime_script_state.text_speed = -0x24;
    if (log_flags & LOG_DEMO_FLOOR) {
        create_pulsing_effect_object();
    }
}

/* Each MapGrid.tile_kind_flags byte controls the flags applied to a terrain cell. */
enum TileKindFlags {
    KIND_SHOW_NEIGHBOR_SIDES = 1, /* Draw the surrounding tile sides in full */
    KIND_MARK_ADJACENT_SIDES = 2, /* Set the side display flag on each orthogonal neighbor within the map */
    KIND_CAN_FADE = 4, /* Allow the camera obstruction scan to fade this tile */
    KIND_FADE_WITH_HEIGHT = 8, /* Include height when marking this tile for fading */
    KIND_HOVER_ONLY = 0x20, /* Set TILE_HOVER_ONLY on the cell */
    KIND_CHECK_HEIGHT = 0x40, /* Check occupant height before rejecting this tile */
    KIND_BLOCKED = 0x80, /* Set TILE_BLOCKED on the cell */
};

/* Applies tile-kind flags to a map rectangle, marking adjacent cells for kinds that require it. */
void apply_tile_flags_to_rectangle(s16 start_x, s16 start_y, s16 width, s16 height) {
    s32 tile_y;
    s32 tile_x;
    DungeonGenerationCell *tiles_base;
    s16 row_width;
    s32 col;
    s32 row;
    u32 tile_id;
    u8 *flag_table;
    u8 *tile_flags;
    u8 *kind_flags;
    u8 *movement_kind_flags;
    DungeonGenerationCell *tile;
    MapGrid *map;
    GameWork *game_work;

    game_work = &g_game_work;
    map = &game_work->map;
    flag_table = map->tile_kind_flags;
    if (flag_table != NULL) {
        row = 0;
        tiles_base = game_work->map.cells;
        tile_flags = flag_table;
        if (height > 0) {
            do {
                col = 0;
                if (width > 0) {
                    tile_y = start_y + row;
                    row_width = width;
                    do {
                        tile = tiles_base + ((tile_y << map->shiftX) + start_x + col);
                        tile_id = tile->kind;
                        kind_flags = tile_flags + tile_id;
                        if (*kind_flags & KIND_SHOW_NEIGHBOR_SIDES) {
                            tile->flags |= TILE_SHOWS_NEIGHBOR_SIDES;
                        }
                        if (*kind_flags & KIND_CAN_FADE) {
                            tile->flags |= TILE_CAN_FADE;
                        }
                        if (*kind_flags & KIND_FADE_WITH_HEIGHT) {
                            tile->flags |= TILE_FADE_WITH_HEIGHT;
                        }
                        if (*kind_flags & KIND_HOVER_ONLY) {
                            tile->flags |= TILE_HOVER_ONLY;
                        }
                        tile_x = col + start_x;
                        if (*kind_flags & KIND_MARK_ADJACENT_SIDES) {
                            if (tile_x > 0) {
                                tile[-1].flags |= TILE_SHOWS_NEIGHBOR_SIDES;
                            }
                            if (tile_x < ((1 << map->shiftX) - 1)) {
                                tile[1].flags |= TILE_SHOWS_NEIGHBOR_SIDES;
                            }
                            if (tile_y > 0) {
                                tile[-(1 << map->shiftX)].flags |= TILE_SHOWS_NEIGHBOR_SIDES;
                            }
                            if (tile_y < ((1 << map->shiftY) - 1)) {
                                tile[1 << map->shiftX].flags |= TILE_SHOWS_NEIGHBOR_SIDES;
                            }
                        }
                        movement_kind_flags = tile_flags + tile_id;
                        if (*movement_kind_flags & KIND_BLOCKED) {
                            tile->flags |= TILE_BLOCKED;
                        }
                        if (*movement_kind_flags & KIND_CHECK_HEIGHT) {
                            tile->flags |= TILE_CHECK_HEIGHT;
                        }
                        col += 1;
                    } while (col < row_width);
                }
                row += 1;
            } while (row < height);
        }
    }
}

/* Applies the tile-kind flags to the whole map. */
void apply_tile_kind_flags_across_map(void) {
    GameWork *game_work = &g_game_work;
    MapGrid *map = &game_work->map;

    apply_tile_flags_to_rectangle(0, 0, 1 << map->shiftX,
                                  1 << map->shiftY);
}

/* Initialise seven empty monster cache slots in order, four for floor monsters, two for familiars and one for a
 * summoned monster.
 */
void init_monster_resource_cache_slots(void) {
    s16 next_type1_count;
    s16 next_type3_count;
    s16 type1_count;
    s16 type3_count;
    MonsterResourceSlot *record;
    short record_index;
    s32 record_kind;
    record = monster_resource_cache_slots;
    type1_count = 0;
    record_index = 0;
    record_kind = MONSTER_SLOT_FLOOR;
    do {
        next_type1_count = type1_count + 1;
        type1_count = next_type1_count;
        record->type = record_kind;
        record->cache_index = record_index;
        record_index += 1;
        record->resource_id = MONSTER_RESOURCE_FREE;
        record->ref_count = 0;
        record->factory = NULL;
        record++;
    } while (next_type1_count < MONSTER_CACHE_FLOOR_SLOTS);
    type3_count = 0;
    record_kind = MONSTER_SLOT_FAMILIAR;
    do {
        next_type3_count = type3_count + 1;
        type3_count = next_type3_count;
        record->type = record_kind;
        record->cache_index = record_index;
        record_index += 1;
        record->resource_id = MONSTER_RESOURCE_FREE;
        record->ref_count = 0;
        record->factory = NULL;
        record++;
    } while (next_type3_count < MONSTER_FAMILIAR_SLOTS);
    record->type = MONSTER_SLOT_SUMMONED;
    record->resource_id = MONSTER_RESOURCE_FREE;
    record->ref_count = 0;
    record->cache_index = record_index;
    record->factory = NULL;
}

/* Empties the monster resource cache records and gives each its type and cache index; the last one also loses its
 * factory. */
void reset_monster_resource_slots(void) {
    s16 next_count;
    s16 count;
    MonsterResourceSlot *record;
    s16 record_id;
    s8 record_type;

    record = monster_resource_cache_slots;
    count = 0;
    record_id = count;
    record_type = MONSTER_SLOT_FLOOR;
    do {
        next_count = count + 1;
        count = next_count;
        record->type = record_type;
        record->resource_id = MONSTER_RESOURCE_FREE;
        record->ref_count = 0;
        record->cache_index = record_id;
        record_id += 1;
        record++;
    } while (next_count < MONSTER_CACHE_FLOOR_SLOTS);
    count = 0;
    record_type = MONSTER_SLOT_FAMILIAR;
    do {
        next_count = count + 1;
        count = next_count;
        record->type = record_type;
        record->resource_id = MONSTER_RESOURCE_FREE;
        record->ref_count = 0;
        record->cache_index = record_id;
        record_id += 1;
        record++;
    } while (next_count < MONSTER_FAMILIAR_SLOTS);
    record->type = MONSTER_SLOT_SUMMONED;
    record->resource_id = MONSTER_RESOURCE_FREE;
    record->ref_count = 0;
    record->cache_index = record_id;
    record->factory = NULL;
}

/* Clear all seven entries in the monster code cache ID table. A queued read for a floor monster or familiar stores the negated species ID. */
void clear_monster_resource_cache_ids(void) {
    s32 byte_index;
    for (byte_index = MONSTER_CACHE_SUMMONED; byte_index >= 0; byte_index--) {
        monster_resource_cache_ids[byte_index] = 0;
    }
}

/* Clear x and y together and z separately, leaving each vector's pad intact. */
void clear_saved_view_vectors(void) {
    SavedViewVectors *vectors = &saved_view_vectors;
    s32 *words = (s32 *)vectors; /* BYTES: one word store clears x and y of a vector; two halfword stores compile differently */

    words[0] = 0;
    vectors->view_offset.vz = 0;
    words[2] = 0;
    vectors->view_rotation_offset.vz = 0;
    words[4] = 0;
    vectors->camera_position.vz = 0;
    words[6] = 0;
    vectors->camera_rotation.vz = 0;
}

/* Initial state_flags of the carried player record. */
#define PLAYER_INITIAL_STATE_FLAGS 0x6000 /* Start on the player side as a party member */

/* Sets Koh's starting stats, restores the stored familiars and copies the items and familiars into the run's carried
 * data. */
void init_koh_properties_and_entry_tables(void) {
    FamiliarRecord *familiar;
    s32 i;

    GAME_STATE->carry.player.attack = 5;
    GAME_STATE->carry.player.current_attack = 5;
    GAME_STATE->carry.player.defense = 4;
    GAME_STATE->carry.player.current_defense = 4;
    GAME_STATE->carry.player.agility = 4;
    GAME_STATE->carry.player.luck = 100;
    GAME_STATE->carry.player.level_max_hp = 16;
    GAME_STATE->carry.player.hp = 16;
    GAME_STATE->carry.player.exp_reward = 16;
    GAME_STATE->carry.player.level = 1;
    GAME_STATE->carry.player.property_flags = 0x6000;
    GAME_STATE->carry.player.state_flags = PLAYER_INITIAL_STATE_FLAGS;
    GAME_STATE->carry.player.species = MONSTER_PLAYER;
    GAME_STATE->carry.player.experience = 0;
    GAME_STATE->carry.player.attack_power = 0;
    GAME_STATE->carry.player.defense_power = 0;
    GAME_STATE->carry.player.facing = ANGLE_QUARTER_TURN;
    for (i = ACTOR_LAST_STATUS_SLOT; i >= 0; i--) {
        GAME_STATE->carry.player.status[i].type = STATUS_NONE;
        GAME_STATE->carry.player.status[i].timer = 0;
    }

    GAME_STATE->carry.player.weapon_index = CARRY_INDEX_NONE;
    GAME_STATE->carry.player.shield_index = CARRY_INDEX_NONE;
    GAME_STATE->carry.player.talent_flags = 0;

    for (i = FAMILIAR_RECORD_COUNT - 1; i >= 0; i--) {
        familiar = &familiar_record_storage[i];
        restore_actor_stats_from_snapshot(familiar, &GAME_STATE->item_monsters[i]);
        familiar_record_slots[i] = familiar;
    }

    for (i = CARRIED_ITEM_COUNT - 1; i >= 0; i--) {
        GAME_STATE->carry.items[i] = GAME_STATE->items[i];
        GAME_STATE->carry.item_list[i] =
            get_bounded_stride_index((unsigned long)GAME_STATE->item_list[i], (unsigned long)GAME_STATE->items,
                                     sizeof(DungeonItemEntry), CARRIED_ITEM_COUNT);
        GAME_STATE->carry.familiar_records[i] = familiar_record_storage[i];
        GAME_STATE->carry.familiar_slots[i] =
            get_bounded_stride_index((unsigned long)familiar_record_slots[i], (unsigned long)familiar_record_storage,
                                     sizeof(FamiliarRecord), FAMILIAR_RECORD_COUNT);
    }

    GAME_STATE->carry.dungeon_money = 0;
    GAME_STATE->carry.luck_phase = 0;
}

/* Stop new monsters from randomly taking a healing herb off the floor. Picket's Water Medal check still runs. */
void disable_random_monster_pickups(void) {
    random_pickup_enabled = 0;
}

/* Unless a log is being restored, starts a 64-frame camera approach to the position from a random point far off, kept
 * inside the map. */
void start_camera_approach_from_random_angle(ObjectPosition *target_position, s16 base_offset) {
    GameView *view = &g_game_work.view;
    MapGrid *map = &g_game_work.map;
    ViewSlotWork *camera = &view->slot[VIEW_SLOT_POSITION].work.tracking;
    s32 angle = (rand() & 0x1FFF) - 0x1000;
    s16 camera_x;
    s16 camera_y;
    s16 depth_offset;

    if (!(system_update_flags & LOG_RESTORE)) {
        camera_x = target_position->x.w.i + rcos(angle) * 2;
        view->camera_position.vx = camera_x;
        if (camera_x < 0) {
            view->camera_position.vx = 0;
        } else if (camera_x >= map->spanX) {
            view->camera_position.vx = map->spanX - 1;
        }
        camera_y = target_position->y.w.i + rsin(angle) * 2;
        view->camera_position.vy = camera_y;
        if (camera_y < 0) {
            view->camera_position.vy = 0;
        } else if (camera_y >= map->spanY) {
            view->camera_position.vy = map->spanY - 1;
        }
        view->camera_position.vz = target_position->z.w.i - 1024;
        view->camera_rotation.parts.camera_rotation_x = 0;
        view->camera_rotation.parts.viewAngle = (rand() & 1) ? ANGLE_HALF_TURN : -ANGLE_HALF_TURN;
        camera->vector = &camera->target_point;
        camera->mode = VIEW_OPENING_APPROACH;
        camera->transition_frames_left = 64;
        camera->target = target_position;
        camera->phase = VIEW_MOVE_IN;
        camera->target_view_offset_z = base_offset;
        view->slot[VIEW_SLOT_POSITION].callback = ease_camera_to_target_then_follow_player;
        depth_offset = base_offset + (camera->transition_frames_left + 1) * 48;
        view->view_offset.parts.vz = depth_offset;
        camera->depth_offset = depth_offset;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
