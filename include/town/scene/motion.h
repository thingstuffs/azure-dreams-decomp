#ifndef TOWN_SCENE_MOTION_H
#define TOWN_SCENE_MOTION_H
/* Prototypes of the functions defined in src/town/scene/motion/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"

struct TownObjectSet;

/* Body of a scattered seed node: spawn_scattered_seed_effect sets its tick count and installs
 * advance_three_component_motion, which moves the node until the count runs out. */
typedef struct ScatteredSeedEffectBody {
    /* 0x00 */ u8 pad_00[0xE];
    /* 0x0E */ u16 ticks;
} ScatteredSeedEffectBody;

struct MovingCollider;
struct CollisionOverlap;
struct CollisionScratch;
struct ScenePositionEntry;
struct SpriteFrameState;

void apply_bound_adjustments(struct MovingCollider *collider, ObjectPosition *position);

/* clamp_position_y_to_bounds.c */
void clamp_position_y_to_bounds(struct MovingCollider *collider, ObjectPosition *position);

/* advance_player_position_by_step.c */
void advance_player_position_by_step(void);
s32 nudge_scene_y_in_state_two(void);
s32 shift_scene_position_in_state_three(void);

/* advance_three_component_motion.c */
void advance_three_component_motion(ScatteredSeedEffectBody *effect, ObjectPosition *motion);

/* apply_entry_position.c */
s32 apply_entry_position(struct ScenePositionEntry *entries, void *object, struct TownObjectSet *context, s32 selection);

/* blend_position_and_trace.c */
void blend_position_and_trace(s32 first_input, s32 second_input, s32 blend_weight, s32 remaining_weight);

/* build_visible_tile_quads.c */
void initialize_scene_slot_45(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);

/* check_scene_callback_and_position.c */
s32 check_scene_callback_and_position(void);

/* min_sampled_position_minus_y_offset.c */
s16 min_sampled_position_minus_y_offset(ObjectPosition *source_record);

/* copy_callback_value_to_destination.c */
struct TownSpawnEntry;
void copy_callback_value_to_destination(struct TownSpawnEntry *destination, const void *data);

/* copy_selected_row_to_player_position.c */
void copy_selected_row_to_player_position(void);

/* draw_wrapped_tile_column.c */
void draw_wrapped_tile_column(s16 column, s16 row, s16 scroll_y);

/* enable_position_offset.c */
void enable_position_offset(void);

/* get_box_overlap_axis.c */
struct CollisionOverlap *get_box_overlap_axis(void *first_box, void *second_box);

/* min_sampled_position_minus_x_offset.c */
s16 min_sampled_position_minus_x_offset(ObjectPosition *position);

/* resolve_collider_overlaps.c */
void resolve_collider_overlaps(struct MovingCollider *collider, ObjectPosition *position);

/* motion.c */
struct TimedSoundObject;
void play_timed_sound_sequence(struct TimedSoundObject *record);

/* place_player_at_fixed_position.c */
#include "town/scene/fixed_position.h"

/* run_scene_callback_with_position_shift.c */
void run_scene_callback_with_position_shift(void);

/* scale_scene_position.c */
void scale_scene_position(void);

/* set_active_position_state_record.c */
void set_active_position_state_record(void);

/* set_player_position_record.c */
void set_player_position_record(void);

/* shift_scene_position.c */
void shift_scene_position(void);

/* submit_player_position_record.c */
void submit_player_position_record(void);

/* submit_position_record_copy.c */
void submit_position_record_copy(void);

/* apply_collider_y_response.c */
void apply_collider_y_response(struct MovingCollider *collider, ObjectPosition *position, struct CollisionScratch *entry);

/* update_motion_and_brightness.c */
struct SpriteFrameState;
void update_motion_and_brightness(void *object, ObjectPosition *motion, struct SpriteFrameState *visual);

/* apply_collider_z_response.c */
void apply_collider_z_response(struct MovingCollider *collider, ObjectPosition *position, struct CollisionScratch *entry);

void shift_scene_position_left_down(void);

extern s32 D_80017954;
extern s32 D_800190C0[3];
extern u8 D_800D756C[];
extern u8 D_800D7574[];
extern u8 D_800D759C[];
extern u8 D_800D75A0[];

extern char blend_position_first_vector_label[8];
extern char blend_position_result_vector_label[8];
extern char blend_position_second_vector_label[8];
#endif
