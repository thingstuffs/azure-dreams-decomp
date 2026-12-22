#ifndef DUNGEON_EFFECT_MOTION_H
#define DUNGEON_EFFECT_MOTION_H
struct OrbitBurstSpell;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
struct ColorEffectSource;
struct ObjectPosition;
void create_brief_positioned_color_effect(struct ColorEffectSource *source, s32 color);
void * create_orbit_sprite_at_index(struct ObjectPosition *origin, s16 index);
s32 draw_counter_rotating_cylinders(struct OrbitBurstSpell *spell, MovingPosition *center, s32 unused_value);
void spawn_jittered_child_effect( struct ObjectNodeHeader *source, s16 field_34, s32 field_28, s16 field_52, s16 offset_x, s16 offset_y, s16 offset_z);
void spawn_variant_effect_with_random_motion(s32 pos_x, s32 pos_y, s32 pos_z, u32 variant);
struct OrbitTrailBody;
void update_orbit_projectile_trail(struct OrbitTrailBody *trail, ObjectPosition *position);

/* Position callback work shared by the motion and launcher camera setters. */
typedef struct TrackedCameraWork {
    void *payload_start;
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_0A[2];
    ObjectPosition *target;
    u8 pad_10[4];
    s32 mode;
    s32 unk_18;
    u8 pad_1C[4];
    void *unk_20;
    s16 transition_frames_left;
    s16 target_view_offset_z;
    s32 unk_28;
} TrackedCameraWork;

/* Body allocated by create_item_drop_effect and advanced until the item is
 * placed at its saved grid position. */
typedef struct ItemDropEffectBody {
    /* PAD: Bytes 0x00-0x97, 0x9C-0xA1, 0xA6-0xAF keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x98];
    DungeonItemEntry item; /* the dropped item; placed on the floor when the drop lands */
    u8 pad_9C[0x6];
    s16 state;
    u16 frames_left;
    u8 pad_A6[0xA];
    s16 grid_x;
    s16 grid_y;
} ItemDropEffectBody;

void animate_item_drop_effect(ItemDropEffectBody *body, ObjectPosition *motion, SpriteFrameState *display);

/* Body allocated with flags 0x201 by the bank timed-visual sequence and its
 * relinks. create_cylindrical_effect decrements +0x48, advances +0x4C and
 * toggles +0x58. The spawner copies the attachment origin to +0x0C..+0x10. */
typedef struct CylindricalEffectWork {
    /* PAD: Bytes 0x00-0x0B, 0x14-0x47, 0x4A-0x4B, 0x4E-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0xC];
    SVECTOR origin;
    u8 pad_14[0x34];
    u16 timer;
    u8 pad_4A[2];
    s16 stage;
    u8 pad_4E[0xA];
    s32 shade;
} CylindricalEffectWork;

/* Effect parameters and countdown used by update_spiral_spawner. */
typedef struct SpiralingEffectObjectBody {
    /* PAD: The 42 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0xC];
    ActorRecord *target;
    u8 pad_10[0x16];
    s16 facing;
    u8 pad_28[0x4];
    s16 frames_left;
    u8 pad_2E[0x2];
    s16 spell_variant;
} SpiralingEffectObjectBody;

/* Set to 1 by running particle/point effects every frame; the effect
 * controller in entry_play_sound_if_enabled clears it and finishes the effect
 * once a whole period passes with it still clear. */
extern s16 particle_effect_active;

/* Functions and data declared for other files. */
s32 draw_concentric_effect_layers(struct OrbitBurstSpell *spell, s32 position, s32 render_param);
s32 draw_static_cylinder_pair(struct OrbitBurstSpell *spell, s32 position, s32 render_param);
void update_spiral_spawner(SpiralingEffectObjectBody *effect_state);

/* Both flight sprites keep the parent spell in their node body. */
struct OrbitBurstSpell;

typedef struct LinkedCounterSpriteBody {
    /* PAD: Bytes 0x00-0x0B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0xC];
    struct OrbitBurstSpell *owner;
} LinkedCounterSpriteBody;

struct ObjectNodeHeader;
struct ObjectNodeHeader *allocate_effect_at_coordinates(struct OrbitBurstSpell *owner, struct ObjectPosition *source_coords);
struct DelayedSpellSprite;
void advance_delayed_sprite_animation(struct DelayedSpellSprite *state_data, ObjectPosition *unused_position, SpriteFrameState *sprite);
void advance_linked_object_counter(LinkedCounterSpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

void select_target_sprite_scale(ActorRecord *actor, s32 pair_index);

/* Orbit center and angle for the indexed-color sprite. */
typedef struct IndexedColorSpriteBody {
    u16 center_x;
    u16 center_y;
    s16 center_z;
    u8 pad_06[2];
    s16 orbit_angle;
} IndexedColorSpriteBody;

void advance_orbit_and_position(IndexedColorSpriteBody *orbit, ObjectPosition *position, SpriteFrameState *sprite);

/* Target ownership marker written when the homing effect completes. */
typedef struct RadialOffsetSpriteEffectBody {
    /* PAD: Bytes 0x00-0x07 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x8];
    s16 angle;
} RadialOffsetSpriteEffectBody;

void update_sprite_angle_and_drop(RadialOffsetSpriteEffectBody *angle_source, ObjectPosition *position, SpriteFrameState *sprite);

/* Radius, rotation, and countdown for a spiraling effect. */
typedef struct SpiralingBody {
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    ActorRecord *target;
    s16 center_x;
    s16 center_y;
    u16 center_z;
    u8 pad_16[0xE];
    s16 state;
    u16 start_angle;
    s16 orbit_angle;
    u16 frame_count;
    s16 frames_left;
    u8 pad_2E[0x4];
    s16 mirrored;
    s16 radius;
} SpiralingBody;

s32 random_below_limit(s32 limit);

#include "shared/dungeon_effect_views.h"
#include "shared/sprite_source.h"
s32 draw_ball_effect_points(PointRecord *first_point, ObjectPosition *first_position);

void retire_finished_sprite_effect(void *body, ObjectPosition *position, SpriteFrameState *sprite);
void *create_random_rotation_effect_sprite(struct OrbitBurstSpell *owner, struct ObjectPosition *position);
void advance_random_rotation_flight_sprite(LinkedCounterSpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

void *create_effect_sprite_at(struct ObjectPosition *origin);
void spawn_sprite_at_random_radial_offset(struct ObjectPosition *origin);
s32 dispatch_effect_rendering(struct OrbitBurstSpell *spell, s32 position, s32 render_param);

extern u8 paired_sequence_ellipse_parameters[];
extern u8 paired_sequence_link_text[];
extern u8 paired_sequence_second_line_text[];
extern u8 paired_sequence_target_suffix_text[];
void D_8010CB64(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_8010D648(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 shuffled_clear_column_order[48];
extern s32 shuffled_clear_pixel_block[4];
extern u8 shuffled_clear_row_order[44];


#endif
