#ifndef TOWN_SCENE_MOTION_H
#define TOWN_SCENE_MOTION_H
/* Prototypes of scene motion, collision and position routines, with some of the old minigame program. */

#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"

struct SceneObjectSet;

/* Body of a scattered seed node: old_tako_create_brief_particle sets its tick count and installs
 * old_tako_advance_particle_until_timeout, which moves the node until the count runs out. */
typedef struct ScatteredSeedEffectBody {
    /* PAD: Bytes 0x00-0x0D keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    /* 0x00 */ u8 pad_00[0xE];
    /* 0x0E */ u16 ticks;
} ScatteredSeedEffectBody;

struct MovingCollider;
struct CollisionOverlap;
struct CollisionScratch;
struct ScenePositionEntry;
struct SpriteFrameState;

/* clamp_position_y_to_bounds.c */
void clamp_position_y_to_bounds(struct MovingCollider *collider, ObjectPosition *position);

/* advance_player_position_by_step.c */
void advance_player_position_by_step(void);
s32 nudge_scene_y_in_state_two(void);
s32 shift_scene_position_in_state_three(void);

/* old_tako_advance_particle_until_timeout.c */
void old_tako_advance_particle_until_timeout(ScatteredSeedEffectBody *effect, ObjectPosition *motion);

/* apply_entry_position.c */
void *update_entry_flags_and_get_response(struct ScenePositionEntry *entries, s16 *required_flags, struct SceneObjectSet *set, s32 selection);

/* blend_position_and_trace.c */
void blend_position_and_trace(s32 first_input, s32 second_input, s32 blend_weight, s32 remaining_weight);

/* init_aunt_pool_person.c */
void init_aunt_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

/* check_scene_callback_and_position.c */
s32 is_scene_y_below_limit(void);

/* min_sampled_position_minus_y_offset.c */
s16 min_sampled_position_minus_y_offset(ObjectPosition *motion);

/* copy_callback_value_to_destination.c */
struct TownSpawnEntry;
void copy_spawn_offsets_by_callback_index(struct TownSpawnEntry *destination, const void *offset_list);

/* copy_selected_row_to_player_position.c */
void store_selected_dish_in_script_var(void);

/* old_slots_draw_reel.c */
void old_slots_draw_reel(s16 column, s16 row, s16 scroll_y);

/* enable_position_offset.c */
void request_vivian_outing_rescan(void);

/* get_box_overlap_axis.c */
struct CollisionOverlap *get_box_overlap_axis(struct SceneCollider *first_box, struct MovingCollider *second_box);

/* min_sampled_position_minus_x_offset.c */
s16 min_sampled_position_minus_x_offset(ObjectPosition *position);

/* resolve_collider_overlaps.c */
void resolve_collider_overlaps(struct MovingCollider *collider, ObjectPosition *position);

/* old_tako_tick_timed_sound.c */
struct TimedSoundObject;
void old_tako_tick_timed_sound(struct TimedSoundObject *object);

#include "town/scene/fixed_position.h"

/* run_scene_callback_with_position_shift.c */
void run_scene_callback_with_position_shift(void);

/* scale_scene_position.c */
void scale_scene_position(void);

/* set_active_position_state_record.c */
void install_birth_step_and_default_script(void);

/* set_player_position_record.c */
void set_player_position_record(void);

/* shift_scene_position.c */
void shift_scene_position(void);

/* submit_player_position_record.c */
void save_position_and_reset_camera_chase(void);

/* submit_position_record_copy.c */
void reset_camera_chase_with_repeated_x(void);

/* old_tako_update_tinted_particle.c */
struct SpriteFrameState;
void old_tako_update_tinted_particle(void *object, ObjectPosition *motion, struct SpriteFrameState *visual);

/* Script command for building on the scene lot. */
void build_scene_land_building(void);

void shift_scene_position_left_down(void);

extern s32 birth_rescan_requested;
extern ObjectPosition cherrl_house_player_position;
extern void **town_scene_slot_45_animation_tables[];
extern PersonDescriptor town_scene_slot_45_descriptor[];
extern TownStateHandler town_scene_slot_45_state_handlers[];
extern TownIndexedHandler town_scene_slot_45_indexed_handlers[];

extern char blend_position_first_vector_label[8];
extern char blend_position_result_vector_label[8];
extern char blend_position_second_vector_label[8];
#endif
