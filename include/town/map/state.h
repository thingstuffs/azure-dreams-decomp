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
void cycle_prop_animation_until_done(struct TownObjectRecord *self, struct ObjectPosition *unused_position, SpriteFrameState *sprite);

/* flag_nodes_by_id.c */
void remove_nodes_by_update_callback(void (*update_callback)());

/* initialize_white_points_effect.c */
void initialize_white_points_effect(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *unused_sprite);

/* initialize_town_camera_states.c */
void initialize_town_camera_states(void);

/* initialize_secondary_view_state.c */
void initialize_secondary_view_state(struct MapSecondaryCallbackState *view_state);

/* initialize_randomized_velocity_object.c */
void init_shaded_ring_prop_and_map_tiles(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite);

/* cycle_prop_animation.c */
void cycle_prop_animation(struct TownObjectRecord *prop, struct ObjectPosition *unused_position, SpriteFrameState *sprite);

/* initialize_midpoint_tracking.c */
void initialize_midpoint_tracking(struct TownCameraState *camera);

/* run_prop_callback_or_retire.c */
void run_prop_callback_or_retire(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* retire_record_when_status_clear.c */
void retire_record_when_status_clear(TownObjectRecord *object);


/* store_state_and_update_grid_center.c */
void select_building_and_toggle_scene_flag(s8 building_id);

/* spin_object_until_outside_bounds.c */
void spin_object_until_outside_bounds(TownObjectRecord *object, ObjectPosition *position);

/* fade_sprite_until_animation_ends.c */
void fade_sprite_until_animation_ends(void *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

#endif
