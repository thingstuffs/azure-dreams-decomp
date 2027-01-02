#ifndef TOWN_MAP_STATE_H
#define TOWN_MAP_STATE_H
/* Prototypes of the functions defined in src/town/map/state/. */

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "shared/entity.h"

struct TownObjectRecord;
struct SpriteFrameState;
struct TownCameraState;
struct MapSecondaryCallbackState;

/* fill_wrapped_tile_pair.c */
void fill_wrapped_tile_pair(s16 start_x, s16 start_y, s16 mode, s16 pair_index);

/* cycle_prop_animation_until_done.c */
void cycle_prop_animation_until_done(struct TownObjectRecord *self, struct ObjectPosition *unused_position,
                                     SpriteFrameState *sprite);

/* flag_nodes_by_id.c */
void remove_nodes_by_update_callback(void (*update_callback)());

/* initialize_white_points_effect.c */
void init_white_points_effect(TownObjectRecord *object, ObjectPosition *position,
                              struct SpriteFrameState *unused_sprite);

/* initialize_town_camera_states.c */
void init_town_camera_states(void);

/* initialize_secondary_view_state.c */
void init_secondary_view_state(struct MapSecondaryCallbackState *view_state);

/* init_shaded_ring_prop_and_map_tiles.c */
void init_shaded_ring_prop_and_map_tiles(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* cycle_prop_animation.c */
void cycle_prop_animation(struct TownObjectRecord *prop, struct ObjectPosition *unused_position,
                          SpriteFrameState *sprite);

/* initialize_midpoint_tracking.c */
void init_midpoint_tracking(struct TownCameraState *camera);

/* run_prop_callback_or_retire.c */
void run_prop_callback_or_retire(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* remove_mesh_when_spawn_inactive.c */
void remove_mesh_when_spawn_inactive(TownObjectRecord *object);

/* select_building_and_toggle_scene_flag.c */
void select_building_and_toggle_scene_flag(s8 building_id);

/* update_map_effect_angle_or_remove.c */
void update_map_effect_angle_or_remove(TownObjectRecord *object, ObjectPosition *position);

/* fade_sprite_until_animation_ends.c */
void fade_sprite_until_animation_ends(void *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* The pair_index argument chooses a row of tile_pairs for the home layout. */
enum TilePairIndex {
    HOME_LAYOUT_ORIGINAL = 0, /* The home as it is at the start */
    HOME_LAYOUT_EXPANDED = 1, /* The home after the first extension */
    HOME_LAYOUT_LARGE = 2, /* The home after the last extension */
    TILE_PAIR_FIXED_INDEX = 3, /* Use the final pair of tiles for the fixed furnishing */
};

/* The mode passed to fill_wrapped_tile_pair selects a fixed or home-dependent pair. */
enum TilePairMode {
    TILE_PAIR_FIXED = 1, /* Write the fixed pair only in the original home */
    TILE_PAIR_BY_HOME = 2, /* Use the incoming home layout index to select both tiles */
};

#endif
