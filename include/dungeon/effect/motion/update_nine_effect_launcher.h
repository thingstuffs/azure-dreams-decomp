#include "shared/sprite_part_command.h"
#include "shared/gpu_packets.h"
#include "dungeon/globals.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_OVL_19A332C_H
#define DUNGEON_OVL_19A332C_H
#include "common.h"
#include "shared/animation_views.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"

/* Spell that starts the ellipse launcher, dims the image and restores the tint. */
typedef struct ImageTintTransitionBody {
    SpellEffectHeader spell;
    struct EllipseEffectBody *launcher;
    u8 pad_10[0xA];
    s16 restore_frames;
    u8 pad_1C[0x4];
    s16 dimming;
    s16 dim_frames;
} ImageTintTransitionBody;

typedef struct EllipseEffectBody {
    u8 pad0[8];
    ObjectNodeHeader *owner;
    u8 padC[0x18];
    SVECTOR offset;
    s16 state;
    s16 active;
} EllipseEffectBody;
typedef struct HomingEffectBody {
    /* PAD: Bytes 0x00-0x2F, 0x32-0x35 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x30];
    s16 remaining_ticks;
    u8 pad_32[0x4];
    s16 heading;
} HomingEffectBody;

/* The trail creator writes 16 here. The fade itself tests the sprite color. */
typedef struct TrailFadeBody {
    /* PAD: Bytes 0x00-0x2F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x30];
    s16 initial_value;
} TrailFadeBody;

/* Previous positions stored by the parent and read by attached copies. */
typedef struct LinkedHomingPosition {
    u16 x;
    u16 y;
    u16 z;
    u16 pad_06;
} __attribute__((packed, aligned(2))) LinkedHomingPosition;

/* Animation, movement phases, and links for the launcher's nine parts. */
typedef struct LinkedHomingEffectBody {
    AnimFrame frame;
    /* The high bit selects the saved-position path and is restored in the node address. */
    u32 parent_link;
    ObjectNodeHeader *next_part;
    SVECTOR target_position;
    s16 phase;
    u8 pad_32[0x2];
    s16 timer;
    s16 frame_step;
    u16 heading;
    s16 max_frame;
    s16 min_frame;
    s16 fade_height;
    s16 tile_x;
    s16 tile_y;
    u16 attack_direction;
    u16 tiles_left;
    LinkedHomingPosition history[8];
    s16 part_index;
    u16 phase_counter;
    u8 pad_8C[0x8];
    u16 update_count;
    s16 turn_direction;
    u8 previous_tile_x;
    u8 previous_tile_y;
    u16 aim_timer;
    ActorRecord *target;
} LinkedHomingEffectBody;
/* BYTES: The two approach-completion reads use this view to retain their load order. */
typedef struct ActorPointerSlotView {
    ActorRecord *actor;
} ActorPointerSlotView;
typedef struct ovl_19a332c_81984BF0_S_81984BF0_0 {
    u8 pad_00[0x5C];
    s32 unk_5C;
} ovl_19a332c_81984BF0_S_81984BF0_0;
extern s16 image_tint_update_count;
extern s32 D_800269D0;
extern M2C_UNK tint_transition_image;
extern M2C_UNK tint_transition_vram_row;
extern s16 tint_transition_image_pending;
extern u8 tint_transition_kind;
extern ActorRecord *tint_transition_source;
#include "engine/node/registration.h"
extern s32 launcher_second_ellipse_parameters;
extern s32 double_ellipse_effect_commands;
extern s32 double_ellipse_first_parameters;
#include "engine/graphics/sprite_animation.h"
extern u8 random_motion_particle_sprite_sources[];
extern SpritePartCommand positioned_motion_sprite_data[];
extern s16 curved_trail_sample_count;
/* The first sample saves only the integer halves of the three coordinates. */
extern FixedPosition3D curved_trail_position;
void apply_attack_power_and_element_effects(ActorRecord *, s16, s16, s16, s16, void *, u16);
s32 calculate_planar_heading(s16 start_x, s16 start_y, s16 end_x, s16 end_y);
void draw_textured_ellipse(void *parameters, GpuRect *rectangle, u16 fill_rect, u16 draw_mode); /* kept here: dungeon/effect/screen.h also prototypes the next routine */
/* Unprototyped: the s16 parameters of the definition add conversions at the call in update_nine_effect_launcher.c. */
void spawn_blinking_sprite_flash();
extern u8 linked_homing_part_animated_flags[];
extern u8 homing_effect_frame_particle_counts[];
#include "dungeon/player/actor_sprite_sources.h"
extern LauncherAnimationSlot linked_homing_part_animation_slots[];
extern u8 linked_homing_part_parent_indices[];
s32 draw_linked_model_chain(void *, s32, void *);
extern ObjectNodeHeader *allocate_list_node(s32, void *);
extern s16 get_tile_chebyshev_distance(void *, void *);
extern s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
extern u8 launcher_camera_z_ease_pending_flag[16];
void advance_image_tint_transition(ImageTintTransitionBody *transition);
void update_nine_effect_launcher(EllipseEffectBody *entity, ObjectPosition *position, SpriteFrameState *sprite);
EllipseEffectBody *create_double_ellipse_sprite_effect(ObjectPosition *source_position, ActorRecord *owner_body);
void move_fade_and_expand_effect(HomingEffectBody *effect_data, ObjectPosition *motion, SpriteFrameState *sprite_data);
void *spawn_random_motion_particles(s16 x, s16 y, s16 z, s16 heading, s16 count);
void advance_effect_motion_and_color_fade(HomingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *color);
void *spawn_thirty_two_angled_particles(s16 x, s16 y, s16 z, s16 angle, s32 unused_context);
void fade_effect_color_by_quarter(TrailFadeBody *effect_data, ObjectPosition *unused, SpriteFrameState *color);
ObjectNodeHeader *spawn_effect_actor_or_curved_trail(s16 x, s16 y, s16 z, s16 angle, s16 spawn_actor);
void update_homing_effect_and_attached_copies(LinkedHomingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *visual);
void *create_nine_linked_effects(s32 x, s32 y, s32 z, s32 angle);
void select_sprite_entry_and_clear_flags(SpriteFrameState *sprite, s16 entry_index);
void step_and_clamp_entry_index(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index);
void set_animation_entry_address(SpriteFrameState *sprite, s16 entry_index);
void clear_nonplayer_actor_node_flag(PlayerRecord *unused_actor);
ActorRecord *find_eligible_nearby_entity(SpriteFrameState *source_sprite);
struct TrackedCameraWork;
void ease_launcher_camera(struct TrackedCameraWork *tracker);
s32 set_camera_track_target(ObjectNodeHeader *unused, ObjectPosition *state_key, s32 value, s16 secondary_value);
#endif
