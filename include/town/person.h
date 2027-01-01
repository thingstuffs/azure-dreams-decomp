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
#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"

void init_town_projection_and_lighting(void);
void mia_storker_set(s32 timer, s32 variant, s32 x, s32 y);
void trget_psn_ang_set(s32 object_slot, s32 angle_index);

void install_person_global_state_handler(TownObjectRecord *object);
void noop_transform_callback(TownObjectRecord *unused_0, ObjectPosition *unused_position,
                             SpriteFrameState *unused_sprite);
void mascot_anime_chg(s32 value_index);

typedef struct EffectScaleState {
    /* PAD: Bytes 0x00-0x07 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x8];
    s16 scale_enabled;
} EffectScaleState;

/* Root person countdown callback. */
void apply_setup_on_timeout_variant_1(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* choose_reaction_action_and_heading.c */
void choose_reaction_action_and_heading(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

void move_person_back_to_origin(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void spawn_effect_after_timeout(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

struct SpriteFrameState;
s32 get_clamped_transform_coordinate(ObjectPosition *position);

/* Handlers the person callbacks install: the first two as TownObjectRecord.handler, call_owner_callback as the node's
 * update callback. */
void update_weedy_reaction(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void tick_countdown_toward_target(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void call_owner_callback(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *sprite);

/* Zero-terminated list of directional animations, shared by Weedy's exit, the countdown toward a target and the
 * orbiting object. */
extern TownAnimationSource moving_reaction_entries[];

/* Tables of Bunny and Barten, and the script handlers common to all persons. */
extern TownStateHandler bunny_state_handlers[];
extern TownIndexedHandler common_script_handlers[];
extern TownIndexedHandler bunny_script_action_handlers[];
extern TownAnimationSource *bunny_animation_lists[];
extern PersonDescriptor bunny_descriptor[];
extern TownStateHandler barten_state_handlers[];
extern TownIndexedHandler barten_script_action_handlers[];
extern TownAnimationSource *barten_animation_lists[];
extern PersonDescriptor barten_descriptor[];

void reset_person_heading_three_quarter_turn(TownObjectRecord *object, ObjectPosition *unused_position,
                                             SpriteFrameState *sprite);
void step_person_y_up(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void step_person_y_down(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void step_person_x_up(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void step_person_x_down(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void start_countdown_toward_target(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite);
void start_weedy_exit_offscreen(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite);

void start_person_target_move(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

struct ObjectNodeHeader *create_owner_following_sprite(TownObjectRecord *linked_object);

#include "town/person/state_updates.h"

/* Starts of the mother event pause and of a reaction countdown; both install a state_callback. */

void begin_mother_event_pause(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);
void start_reaction_countdown(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* Shared person movement, position history, reactions and animation setup. */
s32 advance_person_sine_offset(TownObjectRecord *object);
void create_variant_object(s32 variant, s32 x, s32 y);
s16 check_heading_needs_sprite_flip(s32 angle, s16 divisions);
s32 get_map_cell_height_offset(ObjectPosition *coordinates);
/* The history advances only when the follower pushes another sample. */
enum FollowerSample { FOLLOWER_NEWEST = 0, FOLLOWER_FOUR_PUSHES_BACK = 4 };

void load_position_history_entry(Fixed1616 *destination, s32 entry_index);
s32 map_angle_to_cardinal_direction(s16 angle);
s32 quantize_heading_to_sector(s32 referenceAngle, s16 sectorCount);
void push_position_history(void);

void fill_position_history(void);
void init_mother_event_defaults(TownObjectRecord *object);
void set_person_velocity_from_angle(TownObjectRecord *object, TownObjectRecord *unused_object, ObjectPosition *motion);
void apply_town_motion_step(TownObjectRecord *unused_object, TownObjectRecord *unused_same_object,
                            ObjectPosition *motion);

void anyone_now_pos_get(s32 person_id);
struct ObjectNodeHeader *psn_lookable_get(s16 person_id);

s32 check_town_target_and_callback(const void *object);

struct ObjectNodeHeader *create_and_invoke_render_object(TownObjectRecord *owner, s32 resource_index);
void start_mother_event_idle_wait(TownObjectRecord *actor, struct ObjectPosition *position, SpriteFrameState *sprite);
void set_bounce_velocity(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite);
void move_object_velocity(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *unused_sprite);
void step_falling_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void set_record_data_pointer(TownObjectRecord *object);
void set_linked_data_pointer(TownObjectRecord *object);

void hover_kewne_follower_in_place(TownObjectRecord *object, ObjectPosition *coords);

void install_actor_response_tables(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
struct PersonOffsetEffectBody;
void update_person_effect_fade(struct PersonOffsetEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);

void clear_mother_event_record_field(TownObjectRecord *object, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite);

/* start_reaction_ease_toward_anchor.c */
void start_reaction_ease_toward_anchor(TownObjectRecord *object);
/* start_reaction_move_toward_target.c */
void start_reaction_move_toward_target(TownObjectRecord *object);
void start_reaction_ease_to_target(TownObjectRecord *object, ObjectPosition *unused_position,
                                   SpriteFrameState *unused_sprite, struct GameWork *unused_game);

void apply_setup_on_timeout_variant_2(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
s32 check_actor_uses_owner_followed_headings(TownObjectRecord *actor);
void choose_random_movement_direction(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);

void animate_scale_and_restore(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

extern TownAnimationSource *bunny2_animation_lists[];

extern PersonDescriptor bunny2_descriptor[];

extern TownStateHandler bunny2_state_handlers[];

extern TownIndexedHandler bunny2_script_action_handlers[];

void init_bunny2_person(TownObjectRecord *object, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite);

void restore_heading_when_timer_ends(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void spin_actor_then_restore_heading(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void update_nico_reaction(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern TownIndexedHandler reaction_action_handlers[];

void randomize_person_color(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *position,
                            SpriteFrameState *sprite);
void forward_mother_event_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
struct ObjectNodeHeader *create_bouncing_effect_object(ObjectPosition *source_pos);
void count_down_and_select_next_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void turn_object_after_timeout(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite);

struct TownObjectRecord;

/* Linked copy of replace_object_entry_and_apply_setup. */
void set_mia_initial_entries_and_apply_setup(struct TownObjectRecord *, struct ObjectPosition *,
                                             struct SpriteFrameState *);

void apply_setup_on_timeout_variant_3(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void replace_object_entry_and_apply_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* The random direction selects an axis and a side of the roaming area to test. */
enum RoamDirection {
    ROAM_POSITIVE_X = 0, /* Try the upper X bound and face a quarter turn */
    ROAM_POSITIVE_Y = 1, /* Try the upper Y bound and face heading zero */
    ROAM_NEGATIVE_X = 2, /* Try the lower X bound and face three quarters of a turn */
    ROAM_NEGATIVE_Y = 3, /* Use the remaining draw to try the lower Y bound and face half a turn */
    ROAM_DIRECTION_COUNT = 4, /* Draw from all four cardinal moves before testing the bounds */
};

#endif
