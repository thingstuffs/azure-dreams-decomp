#ifndef TOWN_MAP_H
#define TOWN_MAP_H
struct ObjectPosition;
struct TimedPrimitiveBody;
struct MapSecondaryCallbackState;
struct TownObjectRecord;

#include "town/map/body.h"
struct TownObjectRecord;

#include "common.h"
#include "shared/dungeon_delay_views.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/map/surface_queries.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/town_pointees.h"
#include "shared/vector.h"
#include "town/map/animation.h"
#include "shared/town_object.h"
#include "town/map/variant_data.h"
#include "shared/sprite_source.h"

/* Scratchpad slots of draw_randomized_white_points: RotTransPers(position, screen, depth_cue, gte_flag)
 * returns the ordering-table index. */
typedef struct WhitePointScratch {
    /* 0x000 */ SpriteLinkedCorner screen;
    /* 0x004 */ u32 ot_index;
    /* 0x008 */ s32 depth_cue;
    /* 0x00C */ s32 gte_flag;
    /* 0x010 */ u32 *ordering_table;
    /* 0x014 */ SVECTOR position;
} WhitePointScratch;
#define WHITE_POINT_SCRATCH ((WhitePointScratch *)0x1F800000)

struct SpriteLinkedScratch;
struct GameWork;
struct SpriteFrameState;
struct TownCameraState;
struct TownMapSpawnState;
struct SpriteQuadScratch;

/* advance_ring_color_phases.c */
void update_ring_color_phases(TownObjectRecord *unused, ObjectPosition *position, SpriteFrameState *unused_sprite);

/* advance_building_texture_and_palette.c */
void update_building_texture_and_palette(BuildingSelectionHandlerBody *body, ObjectPosition *unused_position,
                                         SpriteFrameState *unused_sprite);

/* akichi_vivian_chk.c */
u8 akichi_vivian_chk(void);

/* set_view_triplet_source.c */
void set_view_triplet_source(IntVector3 *source);

/* apply_building_pending_updates.c */
void apply_building_pending_updates(void);

/* blit_indexed_tile_block_with_origin.c */
void blit_indexed_tile_block_with_origin(s32 dst_x, s32 dst_y, s32 image_id, u16 *dst);

/* blit_tile_block_with_origin.c */
void blit_tile_block_with_origin(s32 dst_x, s32 dst_y, u16 *src, u16 *dst);

/* map_read_lists.c */
void build_current_event_entry_list(void);

/* build_land_building.c */
void BuildLandBuilding(s32 lot, s16 building_id);

/* map_read_lists.c */
void build_map_variant_entry_list(void);

/* check_build_building_land_no.c */
s32 CheckBuildBuildingLandNo(u8 record_key, u8 *slots_out);

/* Halfword of a town map cell */
enum TownMapCell {
    TOWN_CELL_MODEL_MASK = 0x3FFF, /* index of the cell's faces in cell_faces; 0 is nothing */
    TOWN_CELL_SEE_THROUGH = 0x4000, /* set by the scan of the cells in front of the camera; with TOWN_CELL_CAN_FADE the faces are drawn translucent */
    TOWN_CELL_CAN_FADE = 0x8000,
};

/* building_grid.c */
void clear_building_grid(u16 *grid);
void update_active_building_entries(void);
void clear_and_initialize_building_grid(u16 *grid);

/* came_bright_set.c */
void came_bright_set(u32 gray_command);

/* camera_lock_and_restore.c */
void tcame_lock(void);
void tcame_return(void);
void tcame_return_plus(void);

/* check_build_building_land.c */
s32 CheckBuildBuildingLand(s32 record_key);

/* check_required_building_slots.c */
s32 check_required_building_slots(void);

/* reset_tile_coordinate_records.c */
void reset_tile_coordinate_records(void);

/* clear_town_tile_grid.c */
void clear_town_tile_grid(void);

/* request_town_below_selected_building.c */
void request_town_below_selected_building(void);

/* clear_view_gray_command.c */
void clear_view_gray_command(void);

/* shaded_quad_rings.c */
void copy_position_integer_parts(SVECTOR *destination, const ObjectPosition *position);

/* load_building_slot_states.c */
void load_building_slot_states(void);

/* copy_variant_building_tiles.c */
void copy_variant_building_tiles(s16 x, s16 y, u16 *src_tiles);

/* decrease_town_map_y_angle_then_release.c */
void decrease_town_map_y_angle_then_release(TownMapBody *body);

/* decrease_town_map_x_angle_then_release.c */
void decrease_town_map_x_angle_then_release(TownMapBody *body);

/* directional_sprite_effect_g00644.c */
s32 create_directional_sprite_effect(const ObjectPosition *position, s16 angle);
void move_directional_sprite_effect(void *object_data, ObjectPosition *position, SpriteFrameState *sprite);
void update_directional_sprite_loop(TownObjectRecord *object, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);
void init_directional_sprite_loop(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* fading_text_banner.c */
struct TimedColorFadeObject;
struct TimedDisplayDecayBody;
void fade_timed_color_object(struct TimedColorFadeObject *fade_state, s32 unused, SpriteFrameState *visual);
void decay_timed_display_object(struct TimedDisplayDecayBody *body);
void create_fading_text_banner(const char *text, s32 position_offset);

/* entry_and_transitions.c */
void init_door_variant(TownObjectRecord *record_data, struct ObjectPosition *position,
                       struct SpriteFrameState *unused_sprite);
void update_door_object(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void create_door_shared_object(TownObjectRecord *object, TownObjectRecord *unused_context, ObjectPosition *origin,
                               SpriteFrameState *unused_sprite);
void open_door_to_target(TownObjectRecord *object, TownObjectRecord *collision_body);
void noop_door_state(void);
void update_door_open_angle(TownObjectRecord *door);
void tick_door_open_countdown(TownObjectRecord *object);
void update_door_close_angle(TownObjectRecord *door);
struct ObjectNodeHeader *find_door_keyed_node(struct InputRecord *map_change);
void door_open_demo_set_sub(struct InputRecord *map_change, s16 open_ticks);
void door_open_demo_set(struct InputRecord *map_change);
void door_atari_on_off(struct InputRecord *map_change, s16 entry_phase);
void into_dn_door_demo_set(void);
void check_door_entry_and_change_map(TownObjectRecord *actor, TownObjectRecord *collision_body,
                                     ObjectPosition *position);
struct InputRecord;
void change_door_map(TownObjectRecord *door, union TownObjectArgument argument);
void create_door_transition_objects(TownObjectRecord *entity, TownObjectRecord *unused_context, ObjectPosition *origin,
                                    SpriteFrameState *unused_sprite);
void start_door_entry_or_wait(TownObjectRecord *door, TownObjectRecord *collision_body, ObjectPosition *position);
void resume_door_entry_when_script_idle(TownObjectRecord *object, TownObjectRecord *unused_context,
                                        ObjectPosition *unused_position, SpriteFrameState *unused_sprite);
void start_door_transition_effect(TownObjectRecord *door, TownObjectRecord *unused_context, ObjectPosition *position,
                                  SpriteFrameState *sprite);
void update_door_transition_spin(TownObjectRecord *door, TownObjectRecord *unused_context, ObjectPosition *position,
                                 SpriteFrameState *sprite);
void tick_door_countdown(TownObjectRecord *object, TownObjectRecord *collision_body, ObjectPosition *position,
                         SpriteFrameState *sprite);
void into_dn_door_jobs(void);
s32 can_player_use_door(TownObjectRecord *object, TownObjectRecord *collision_body);

/* draw_randomized_white_points.c */
s32 draw_randomized_white_points(struct TownObjectRecord *object, struct ObjectPosition *position,
                                 struct SpriteFrameState *unused_sprite);

/* shaded_quad_rings.c */
void draw_shaded_quad_ring(SpriteFrameState *sprite, ObjectPosition *position);

/* event_fountain_chk.c */
u8 event_fountain_chk(void);

/* fade_timed_primitive.c */
void fade_timed_primitive(struct TimedPrimitiveBody *body, struct ObjectPosition *unused_position,
                          struct SpriteFrameState *sprite);

/* fill_wrapped_four_by_four_grid.c */
void fill_wrapped_four_by_four_grid(s32 start_x, s16 start_y, s16 unused_value);

/* find_sound_entry_or_terminator_index.c */
s32 find_sound_entry_or_terminator_index(s32 map_index);

/* camera_tile_transparency.c */
void append_valid_key_pair(s32 tile_x, s32 tile_y, u32 unused_cell);
s16 mark_see_through_cells_both_ways(s32 dir, s16 start_x, s16 start_y);
s32 mark_see_through_rows_along_direction(s16 direction, s16 start_x, s16 start_y);
void clear_see_through_cells_and_list(void);
void refresh_see_through_tiles_from_camera(void);

/* map_surface_queries.c */
s16 find_min_qualifying_plane_height_at(const IntVector3 *record, SVECTOR **plane_out);

/* grid_base.c */
void copy_nonzero_tiles_to_grid(s16 dst_x, s16 dst_y, u16 *src);

/* increase_town_map_y_angle_then_release.c */
void increase_town_map_y_angle_then_release(TownMapBody *body);

/* init_line_colors.c */
s32 draw_depth_sorted_gradient_lines(TownMapFallingObject *body, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite);

/* building_graphics_setup.c */
void init_building_graphics(void);

/* initialize_building_region_resources.c */
void rebuild_building_regions_and_spawns(void);

/* initialize_building_scene_objects.c */
void place_active_building_and_rebuild_spawns(u16 *grid);

/* init_building_animation_for_map_variant.c */
void create_building_animation_for_map_variant(void);

/* init_town_tile_grid_map.c */
void init_town_tile_grid_map(void);

/* init_town_camera_chase_state.c */
void init_town_camera_chase_state(struct TownCameraState *control);

/* init_ground_object_without_state_callback.c */
void init_ground_object_without_state_callback(TownObjectRecord *record_data, struct ObjectPosition *position,
                                               struct SpriteFrameState *unused_sprite);

/* interpolate_view_components.c */
void interpolate_view_components(struct MapSecondaryCallbackState *transition);

/* building_cursor_input.c */
void select_building_and_request_scene(s32 building_index);
void update_map_cursor_from_input(void);

/* mark_populated_building_entities.c */
void mark_populated_building_entities(void);

/* mark_referenced_building_records.c */
void mark_referenced_building_records(void);

/* track_camera_midpoint.c */
void track_camera_midpoint(struct TownCameraState *camera);
void blend_camera_toward_midpoint(struct TownCameraState *camera);

/* find_smallest_surface_x_over_probes.c */
struct TownProbeSample;
s16 find_smallest_surface_x_over_probes(IntVector3 *position, struct TownProbeSample *offsets, s32 count);

/* no_op_building_callback.c */
void noop_building_callback(struct GameWork *work, s32 size, s32 limit);

/* no_op_catalog_callback.c */
void noop_catalog_callback(void);

/* no_op_entry_callback.c */
void noop_entry_callback(void);

/* no_op_map_callback.c */
void noop_map_callback(void);

/* proximity_sound_triggers.c */
void install_map_trigger_handlers(void);
void run_map_trigger_callbacks(void);

/* p_came_rotset.c */
void p_came_rotset(s32 turn_lock);

/* p_came_set.c */
void p_came_set(s32 height_mode);

/* paired_actor_motion_g00645.c */
void update_randomized_actor_movement(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite,
                                      s32 unused_fourth);
void init_wandering_tori(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
struct EventToriInBody;
void update_tori_pair_motion(struct EventToriInBody *pair);
struct MotionSource;
s32 event_tori_in(struct MotionSource *source);

/* load_and_apply_town_building_tiles.c */
void load_and_apply_town_building_tiles(void);

/* shaded_quad_rings.c */
s32 draw_linked_shaded_quad_rings(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* shaded_quad_rings.c */
void queue_adjacent_shaded_quads(struct SpriteLinkedScratch *strip);

/* radial_motion_effect_g00586.c */
void spawn_radial_effect_objects(ObjectPosition *center, IntVector3 *spread, s32 count);

/* randomized_position_effect_g00585.c */
struct ObjectNodeHeader *create_fading_sprite_with_random_lifetime(ObjectPosition *source_position);
void spawn_effects_at_random_offsets(const ObjectPosition *origin, const IntVector3 *spread, s32 count);

/* cell_model_range_groups.c */
s32 find_containing_range_group(s32 value, s16 **range_groups);
s32 find_shared_range_group(s32 value);
s32 get_cell_height_limit_group(u16 map_cell);

/* replace_active_table_callbacks.c */
void replace_active_table_callbacks(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite);

/* request_event_with_toggled_map_bit.c */
void request_event_with_toggled_map_bit(void);

/* request_town_run_with_toggled_flag.c */
void request_town_run_with_toggled_flag(void);

/* retry_sound_sequence_when_ready.c */
void retry_sound_sequence_when_ready(void);

/* run_map_triggers_or_retire.c */
void run_map_triggers_or_retire(struct TownObjectRecord *body, ObjectPosition *position);

/* update_town_camera_and_view.c */
void update_town_camera_and_view(void);

/* building_graphics_setup.c */
void init_building_scene_assets(void);

/* restore_view_offset_after_player_action.c */
void restore_view_offset_after_player_action(struct MapSecondaryCallbackState *view_state);

/* restore_view_depth_when_player_slows.c */
void restore_view_depth_when_player_slows(struct MapSecondaryCallbackState *view_state);

/* init_paired_radial_effect_spawner.c */
void init_paired_radial_effect_spawner(TownObjectRecord *object, struct ObjectPosition *position,
                                       struct SpriteFrameState *unused_sprite);

/* shaded_tile_rendering.c */
void set_texture_quad_32_uv(u16 texture_page, u16 palette, u8 texture_u, u8 texture_v);
void draw_shaded_map_tiles(void);
void draw_empty_map_cell_quads(u8 *packet_limit);

/* town_sound_selection.c */
struct TownPendingSound;
void copy_selected_sound_pair(struct TownPendingSound *output);
struct TownPendingSound *build_town_sound_selection(s32 unused, s32 map_index);
void load_town_sound_selection(void);
void apply_town_sound_selection(void);

/* load_and_play_sequence.c */
s32 tw_sd_sq_ld_call_sub(s32 stream_index, s32 sequence_command, s32 sequence_flags);
s32 tw_sd_sq_ld_call(s32 stream_index, s32 sequence_command);

/* replay_map_music.c */
s32 town_sd_sq_callagain_sub(s32 sequence_flags);
s32 town_sd_sq_callagain(void);

/* The spawner draws particles inward until F_selfy_magic_trg, emits an outward burst, then counts down to removal. */
typedef struct BurstParticleSpawnerObject {
    /* PAD: Bytes 0x00-0x47, 0x4A-0x4B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    /* 0x00 */ u8 pad_00[0x48];
    /* 0x48 */ s16 timer;
    /* 0x4A */ u8 pad_4A[2];
    /* 0x4C */ s16 state;
} BurstParticleSpawnerObject;

/* spawn_burst_particles_around_origin.c */
void spawn_burst_particles_around_origin(BurstParticleSpawnerObject *self, ObjectPosition *origin);

/* spawn_rain_streaks.c */
void spawn_rain_streaks(struct TownMapSpawnState *spawner);

/* store_normalized_building_code.c */
void store_normalized_building_code(s32 code);

/* single_target_camera_tracking.c */
void follow_camera_target(struct TownCameraState *camera);
void interpolate_camera_to_target(struct TownCameraState *camera);

/* tcame_chase_fix.c */
void tcame_chase_fix(ObjectPosition *target_position);

/* tcame_chase_fix_reset.c */
void tcame_chase_fix_reset(void);

/* tcame_chase_set.c */
void tcame_chase_set(void);

/* tcame_chase_tgt_reset.c */
void tcame_chase_tgt_reset(void);

/* tcame_chase2_set.c */
void tcame_chase2_set(void);

/* textured_resource_strips_g00571.c */
struct MenuAnimationPhaseObject;
struct ObjectPosition;
struct SpriteFrameState;
s32 emit_linked_segment_chain(struct MenuAnimationPhaseObject *anim, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite);
s32 emit_bidirectional_angular_segments(struct MenuAnimationPhaseObject *object, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *sprite);
struct SpriteQuadPacket;
struct SpriteQuadPacket *project_visible_textured_strips(struct MenuAnimationPhaseObject *anim,
                                                         struct SpriteFrameState *sprite,
                                                         struct SpriteQuadScratch *draw_state,
                                                         struct SpriteQuadPacket *prim_buffer, u16 texture_group);
void create_animated_strip_display(s16 resource_index);

/* town_map_mod_yorozu_item.c */
void town_map_mod_yorozu_item(s16 *tile_data, s16 object_type, s32 tile_pair_index);

/* townmap.c */
#include "town/map/town_map_calls.h"

/* town_rain_in.c */
void town_rain_in(s16 base_y, s16 span_y);

/* town_sd_se_callagain.c */
s32 town_sd_se_callagain(void);

/* set_guy_sword_pickup_flag.c */
void set_guy_sword_pickup_flag(TownObjectRecord *body, TownObjectRecord *unused_object,
                               ObjectPosition *unused_position, SpriteFrameState *unused_sprite);

/* tw_sd_se_ld_call.c */
s32 tw_sd_se_ld_call(s32 effect_bank, s32 sound_command);

/* tw_seq_end_chk.c */
s32 tw_seq_end_chk(void);

/* update_angle_driven_offset.c */
void update_angle_driven_offset(TownObjectRecord *object, ObjectPosition *position);

/* update_current_and_saved_coordinates.c */
void update_current_and_saved_coordinates(struct MapSecondaryCallbackState *view_state);

/* update_random_idle_wander.c */
void update_random_idle_wander(struct TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite,
                               s32 unused_context);

/* toggle_prop_mesh_on_interaction.c */
struct LitMeshSprite;
void toggle_prop_mesh_on_interaction(struct TownObjectRecord *prop, struct ObjectPosition *unused_position,
                                     struct LitMeshSprite *mesh, s32 unused_value2);

/* update_view_gray_level.c */
void update_view_gray_level(void);

#define VENUE_LOT_COUNT 5

typedef struct {
    s32 lot_indices[VENUE_LOT_COUNT];
} TownFiveWords;

extern TownFiveWords building_pair_indices;

extern SpriteSourceEntry town_burst_particle_sprite_sources[];

struct EventToriChildBody;
void update_tori_child_sprite(struct EventToriChildBody *actor, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite);

void apply_building_tile_entry_b(s16 x, s16 y, u8 entry_index);
void update_town_map_countdown(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite);

/* The first argument to tw_sd_sq_ld_call selects music for play or the end of a minigame. */
enum TownMinigameSequence {
    TOWN_SEQUENCE_AFTER_GAME = 0x20, /* Play the closing sequence as the mole, Tako or snowball game ends */
    TOWN_SEQUENCE_MINIGAME = 0x24, /* Play the game sequence when the mole, Tako or snowball game begins */
};

#endif
