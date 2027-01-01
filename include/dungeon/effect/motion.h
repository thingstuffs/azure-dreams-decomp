#ifndef DUNGEON_EFFECT_MOTION_H
#define DUNGEON_EFFECT_MOTION_H
struct SpriteFrameState;
struct OrbitBurstSpell;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
struct ObjectNodeHeader;
struct ObjectPosition;
void create_brief_positioned_color_effect(struct ObjectNodeHeader *source, u32 color);
void create_short_positioned_color_effect(struct ObjectNodeHeader *source, u32 color);
void create_medium_positioned_color_effect(struct ObjectNodeHeader *source, u32 color);
void create_long_positioned_color_effect(struct ObjectNodeHeader *source, u32 color);
struct ObjectNodeHeader *create_orbit_sprite_at_index(struct ObjectPosition *origin, s16 index);
s32 draw_counter_rotating_cylinders(struct OrbitBurstSpell *spell, struct ObjectPosition *center,
                                    struct SpriteFrameState *sprite);
void spawn_jittered_child_effect(struct ObjectNodeHeader *source, s16 direction, s32 point_color, s16 brightness,
                                 s16 offset_x, s16 offset_y, s16 offset_z);
void spawn_variant_effect_with_random_motion(s32 pos_x, s32 pos_y, s32 pos_z, u32 variant);
struct OrbitTrailBody;
void update_orbit_projectile_trail(struct OrbitTrailBody *trail, ObjectPosition *position);

/* Body allocated by create_item_drop_effect and advanced until the item is
 * placed at its saved grid position. */
typedef struct ItemDropEffectBody {
    /* PAD: Bytes 0x00-0x97, 0x9C-0xA1, 0xA6-0xAF keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x98];
    DungeonItemEntry item; /* the dropped item; placed on the floor when the drop lands */
    u8 pad_9C[0x6];
    s16 state;
    s16 frames_left;
    u8 pad_A6[0xA];
    s16 grid_x;
    s16 grid_y;
} ItemDropEffectBody;

enum ItemDropPhase {
    ITEM_DROP_BEGIN = 0,
    ITEM_DROP_ARC = 1,
    ITEM_DROP_TRY_PLACE = 2
};

void animate_item_drop_effect(ItemDropEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);

/* Body allocated with flags 0x201 by the bank timed-visual sequence and its
 * relinks. update_blinking_light_beam decrements +0x48, advances +0x4C and
 * toggles +0x58. The spawner copies the attachment origin to +0x0C..+0x10. */
typedef struct CylindricalEffectWork {
    /* PAD: Bytes 0x00-0x0B, 0x14-0x47, 0x4A-0x4B, 0x4E-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0xC];
    SVECTOR origin;
    u8 pad_14[0x34];
    s16 timer;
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
s32 draw_concentric_effect_layers(struct OrbitBurstSpell *spell, struct ObjectPosition *center,
                                  struct SpriteFrameState *sprite);
s32 draw_fixed_size_counter_rotating_cylinders(struct OrbitBurstSpell *spell, struct ObjectPosition *center,
                                               struct SpriteFrameState *sprite);
void update_spiral_spawner(SpiralingEffectObjectBody *effect_state);

/* Both flight sprites keep the parent spell in their node body. */
struct OrbitBurstSpell;

typedef struct LinkedCounterSpriteBody {
    /* PAD: Bytes 0x00-0x0B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0xC];
    struct OrbitBurstSpell *owner;
} LinkedCounterSpriteBody;

struct ObjectNodeHeader;
struct ObjectNodeHeader *create_effect_at_coordinates(struct OrbitBurstSpell *owner,
                                                      struct ObjectPosition *source_coords);
struct DelayedSpellSprite;
void animate_sprite_once_marking_owner_busy(LinkedCounterSpriteBody *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite);

void select_target_sprite_scale(ActorRecord *actor, s16 pair_index);

/* Orbit center and angle for the indexed-color sprite. */
typedef struct IndexedColorSpriteBody {
    u16 center_x;
    u16 center_y;
    s16 center_z;
    u8 pad_06[2];
    s16 orbit_angle;
} IndexedColorSpriteBody;

void update_orbit_and_position(IndexedColorSpriteBody *orbit, ObjectPosition *position, SpriteFrameState *sprite);

/* Body of the sprite spawn_sprite_at_random_radial_offset makes: the random angle, chosen at the spawn, that places it
 * beside the origin and turns it. */
typedef struct RadialOffsetSpriteEffectBody {
    /* PAD: Bytes 0x00-0x07 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x8];
    s16 angle;
} RadialOffsetSpriteEffectBody;

void update_sprite_angle_and_rise(RadialOffsetSpriteEffectBody *angle_source, ObjectPosition *position,
                                  SpriteFrameState *sprite);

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
struct ObjectNodeHeader *create_random_rotation_effect_sprite(struct OrbitBurstSpell *owner,
                                                              struct ObjectPosition *position);
void update_flight_sprite_at_random_rate(LinkedCounterSpriteBody *body, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite);

struct ObjectNodeHeader *create_effect_sprite_at(struct ObjectPosition *origin);
void spawn_sprite_at_random_radial_offset(struct ObjectPosition *origin);
s32 draw_orbit_burst_by_phase(struct OrbitBurstSpell *spell, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite);

extern struct DungeonParameters paired_sequence_ellipse_parameters;
extern u8 paired_sequence_link_text[];
extern u8 paired_sequence_second_line_text[];
extern u8 paired_sequence_target_suffix_text[];
/* Shuffled column and row tables cover the captured LoDown sprite in square blocks. */
enum LodownClearGrid {
    LODOWN_CLEAR_BLOCK_SIDE = 2, /* Use square erase blocks and advance by their side length along each axis */
    LODOWN_CLEAR_LAST_ROW = 43, /* Fill the row order backward from its last slot */
    LODOWN_CLEAR_ROWS = 44, /* Rows of blocks, and the ticks that clearing them takes */
    LODOWN_CLEAR_LAST_COLUMN = 47, /* Fill the column order backward from its last slot */
    LODOWN_CLEAR_COLUMNS = 48, /* Columns of blocks, cleared in shuffled order */
};

extern u8 shuffled_clear_column_order[LODOWN_CLEAR_COLUMNS];
extern u32 shuffled_clear_pixel_block[4];
extern u8 shuffled_clear_row_order[LODOWN_CLEAR_ROWS];

/* particle_effect_active records whether the particle chain or a child ran since the last check. */
enum ParticleActivity {
    PARTICLE_ACTIVITY_IDLE = 0, /* Release the actor and retire the chain if the signal stays clear */
    PARTICLE_ACTIVITY_SEEN = 1, /* Postpone removal until a check finds no more particle updates */
};

/* select_target_sprite_scale bounds pair_index by the number of scale pairs. */
#define TARGET_SCALE_PAIR_COUNT 6 /* Pairs of scales for a target that is hit, one for each tick */

/* Initial packed shade of the bark beam in CylindricalEffectWork.shade. */
#define ZU_BEAM_INITIAL_RED 0x80 /* Start the beam with red at the center and black at the edges */

#endif
