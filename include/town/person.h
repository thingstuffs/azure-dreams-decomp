#ifndef TOWN_PERSON_H
#define TOWN_PERSON_H
#include "town/person/motion.h"

struct GameWork;
struct MovingCollider;
struct ObjectNodeHeader;

#include "common.h"
#include "town/system/object_hooks.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"

void initialize_person_projection(void);
void mia_storker_set(s32 timer, s32 variant, s32 x, s32 y);
void trget_psn_ang_set(s32 object_slot, s32 angle_index);

void install_person_global_state_handler(TownObjectRecord *object);
void no_op_transform_callback(TownObjectRecord *unused_0, ObjectPosition *unused_position, SpriteFrameState *unused_sprite);
void mascot_anime_chg(s32 value_index);

struct ReactionAccumulators;
struct ReactionFlagState;

typedef struct EffectScaleState {
    /* PAD: Bytes 0x00-0x07 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x8];
    s16 scale_enabled;
} EffectScaleState;


/* Root person countdown callback. */
void apply_setup_on_timeout_variant_1(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* choose_reaction_action_and_heading.c */
void choose_reaction_action_and_heading(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);

void advance_mother_event_values(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void spawn_effect_after_timeout(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* The callback's third context has a halfword at +0x12; its other fields
 * are not established by the recovered initializer. */

/* Point descriptor list 1 and the +0x7C table at fixed data; callers pass the
 * whole callback context. */
struct SpriteFrameState;
s32 get_clamped_transform_coordinate(ObjectPosition *position);

/* Handlers the person callbacks install in TownObjectRecord.handler. */
void advance_weedy_reaction(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void tick_countdown_toward_target(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void call_owner_callback(TownObjectRecord *owner, ObjectPosition *motion, SpriteFrameState *sprite);


/* Zero-terminated entry list shared by the quarter-turn and timed-countdown
 * initializers (contents not yet established). */
extern void *moving_reaction_entries[];

/* Person data in registration order. */
extern TownStateHandler bunny_state_handlers[];
extern TownIndexedHandler common_script_handlers[];
extern TownIndexedHandler bunny_script_action_handlers[];
extern void **bunny_animation_lists[];
extern PersonDescriptor bunny_descriptor[];
extern TownStateHandler barten_state_handlers[];
extern TownIndexedHandler barten_script_action_handlers[];
extern void **barten_animation_lists[];
extern PersonDescriptor barten_descriptor[];

void reset_person_heading_three_quarter_turn(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);
void step_person_y_up(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void step_person_y_down(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void step_person_x_up(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void step_person_x_down(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void start_countdown_toward_target(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite);
void init_person_heading_quarter_turn(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite);

void start_person_target_move(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);








void *create_owner_following_sprite(TownObjectRecord *linked_object);

#include "town/person/state_updates.h"

/* Access view of event initialization callbacks at +0x4C/+0x50/+0x6C. */

void begin_mother_event_pause(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);
void start_reaction_countdown(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* Functions and data declared for other files. */
s32 advance_person_sine_offset(TownObjectRecord *object);
void allocate_variant_object(s32 variant, s32 x, s32 y);
s16 check_heading_past_half_sector(s32 angle, s16 divisions);
s32 get_map_cell_step_size(ObjectPosition *coordinates);
void load_position_history_entry(Fixed1616 *destination, s32 entry_index);
s32 map_angle_to_cardinal_direction(s16 angle);
s32 quantize_heading_to_sector(s32 referenceAngle, s16 sectorCount);
void push_position_history(void);

void fill_position_history(void);
void initialize_mother_event_defaults(TownObjectRecord *object);
void set_person_velocity_from_angle(TownObjectRecord *object, TownObjectRecord *unused_object, ObjectPosition *motion);
void apply_town_motion_step(TownObjectRecord *unused_object, TownObjectRecord *unused_same_object, ObjectPosition *motion);

void anyone_now_pos_get(s32 person_id);
struct ObjectNodeHeader *psn_lookable_get(s16 person_id);

s32 check_town_target_and_callback(const void *object);

void *create_and_invoke_render_object(TownObjectRecord *owner, s32 resource_index);
void initialize_mother_event_actor(TownObjectRecord *actor, struct ObjectPosition *motion, SpriteFrameState *sprite);
void set_bounce_velocity(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite);
void move_object_velocity(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *unused_sprite);
void step_falling_object(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite);
void set_record_data_pointer(TownObjectRecord *object);
void set_linked_data_pointer(TownObjectRecord *object);

void update_person_coordinates(TownObjectRecord *object, ObjectPosition *coords);

void install_actor_response_tables(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
struct PersonOffsetEffectBody;
void update_person_effect_fade(struct PersonOffsetEffectBody *effect_record, ObjectPosition *motion, SpriteFrameState *sprite);

void clear_mother_event_record_field(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite);

/* initialize_reaction_data_timer.c */
void start_reaction_vertical_ease(TownObjectRecord *object);
/* initialize_reaction_data_timer_b.c */
void start_reaction_move_toward_target(TownObjectRecord *object);
void start_reaction_ease_to_target(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, struct GameWork *unused_game);

void apply_setup_on_timeout_variant_2(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
s32 check_actor_data_references_match(TownObjectRecord *actor);
void choose_random_movement_direction(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite);

void animate_scale_and_restore(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

extern void **slot_81_first_source_table[];

extern PersonDescriptor slot_81_second_source_table[];

extern TownStateHandler slot_81_first_registration_table[];

extern TownIndexedHandler slot_81_second_registration_table[];

void init_bunny2_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);


void restore_heading_when_timer_ends(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void lower_reaction_output_until_expiry(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void advance_nico_reaction(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern TownIndexedHandler reaction_action_handlers[];

void randomize_person_color(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *position, SpriteFrameState *sprite);
void forward_mother_event_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void *create_bouncing_effect_object(ObjectPosition *source_pos);
void count_down_and_select_next_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* Functions defined in this file. */
void turn_object_after_timeout(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite);

struct TownObjectRecord;

/* Linked copy of replace_object_entry_and_apply_setup. */
void func_800C8644(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

void apply_setup_on_timeout_variant_3(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void replace_object_entry_and_apply_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

#endif
