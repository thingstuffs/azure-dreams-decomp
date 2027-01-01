#ifndef DUNGEON_ENGINE_MENU_EFFECTS_H
#define DUNGEON_ENGINE_MENU_EFFECTS_H
#include "common.h"
#include "dungeon/effect/tracked_sprite.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/def_table.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"

/* Allocated by create_arcing_sprite_with_trail; update_arcing_effect advances its phase and arc. */
typedef struct ArcingEffectBody {
    struct ObjectNodeHeader *source_node;
    struct ObjectNodeHeader *target_node;
    u16 *launch_flags;
    SpritePartCommand *trail_source;
    u8 pad_10[0x10];
    s16 phase;
    u8 pad_22[0x4];
    s16 arc_steps;
    u16 elapsed_ticks; /* counted, not read */
    u8 pad_2A[0x8];
    s16 target_height;
} ArcingEffectBody;

/* The segment updater uses the creator's decay rate for both scale and color. */
typedef struct AttenuatingTrailBody {
    u8 pad_00[2];
    s16 decay_rate;
} AttenuatingTrailBody;

/* Countdown for the sprite whose shade alternates before it expires. */
typedef struct BlinkingFlashBody {
    u8 reserved_00[2];
    u16 ticks_left;
} BlinkingFlashBody;

/* Callback-specific marker body, initialized by create_familiar_selection_marker. */
typedef struct FamiliarMarkerWork {
    ActorRecord **target;
    u8 pad_04[8];
    s16 phase;
    s16 frames_left;
} FamiliarMarkerWork;

/* Wrapped VRAM scroll state stored after the object-node header. */
typedef struct WrappedTextureScrollBody {
    u8 pad_00[2];
    u16 scroll_offset;
    u8 pad_04[8];
    u16 scroll_step;
} WrappedTextureScrollBody;

/* Three channel enables packed by the tile-marker creator. */
typedef struct PulsingTileSpriteBody {
    /* PAD: Bytes 0x00-0x2F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x30];
    SpriteColor channels;
} PulsingTileSpriteBody;

/* The three parts of the active item-target marker share an update callback. */
typedef struct ItemTargetMarkerBody {
    ActorRecord **target;
    s32 vertical_offset;
    Fixed1616 height;
    s16 state;
    s16 timer;
    s16 ticks;
    s16 part_index;
    Fixed1616 target_x;
    Fixed1616 target_y;
    s16 radius;
    u8 pad_1E[2];
    s16 height_bias;
    u8 pad_22[2];
    s16 spin_phase;
    u8 pad_26[2];
    ObjectNodeHeader *leader;
    struct DungeonItemEntry *selection_data;
} ItemTargetMarkerBody;

enum ItemMarkerState { ITEM_MARKER_SELECT = 0, ITEM_MARKER_DISPATCH = 1 };

/* Texture bounds, segment count and vertex colors for draw_textured_ellipse. */
typedef struct DungeonParameters {
    u8 pad0[4];
    u16 tpage;
    u16 clut;
    u8 tex_u;
    u8 tex_v;
    u8 tex_width;
    u8 tex_height;
    u8 radius_x;
    u8 radius_y;
    u16 segment_count;
    SpriteColor center_color;
    SpriteColor outer_color;
} DungeonParameters;

extern DungeonParameters shared_effect_ellipse_parameters;
extern DungeonParameters target_tint_ellipse_parameters;
extern DungeonParameters wave_projectile_ellipse_parameters;
extern DungeonParameters pulsing_bolt_ellipse_parameters;
extern DungeonParameters pulsing_orb_ellipse_parameters;
extern DungeonParameters brightening_effect_ellipse_parameters;

/* Flat line with two packed endpoints. The renderer adjusts both Y halves on the second page. */
typedef struct ScreenLinePacket {
    GpuLinkTag tag;
    SpriteColor color;
    PackedScreenPoint endpoints[2];
} ScreenLinePacket;

/* Growing five-point effect and the state it uses to emit orbiting particles. */
typedef struct FivePointEffectBody {
    u8 pad_00[0xC];
    /* The sprite that the effect draws: 0x24 bytes from here to the points, without the members after them. */
    u8 animation_header[0xC];
    SpriteColor initial_color;
    u16 tpage_abr; /* from here to offset_y the members of SpriteFrameState at the same place: the drawer reads them there */
    u16 clut;
    u16 flags; /* SPRITE_ bits */
    u16 angle_x;
    u16 angle_y;
    u16 angle_z;
    s16 scale_x;
    s16 scale_y;
    u16 offset_x;
    u16 offset_y;
    s16 point_progress[5];
    u8 pad_3A[2];
    s16 point_angles[5];
    u8 pad_46[4];
    s16 phase;
    s16 unk_4C;
    u16 orbit_angle;
    s16 particle_height;
    u8 pad_52[0x6];
    s16 orbit_speed;
    u8 pad_5A[0x2];
    SpriteColor particle_color; /* colour of the orbiting particles (the creator's argument); each channel fades
                                 * by channel / phase_timer per update in the last phase */
    s32 (*completion_routine)(void); /* the creator's argument, called until it returns nonzero */
    s16 phase_timer;
} FivePointEffectBody;

enum FivePointPhase { FIVE_POINT_TRACE = 0, FIVE_POINT_EMIT = 1, FIVE_POINT_FADE = 2 };

/* Particle orbit center, color target and fade state. */
typedef struct OrbitingColorParticleBody {
    SpriteColor target_color;
    u16 center_x;
    u16 center_y;
    s16 origin_z;
    u8 pad0a[0x3E];
    s16 orbit_radius_shift;
    s16 phase;
    s16 ticks_left;
    s16 angle;
    u16 vertical_extent;
    u8 pad52[6];
    u16 angle_step;
} OrbitingColorParticleBody;

void update_familiar_selection_marker(FamiliarMarkerWork *marker, ObjectPosition *position, SpriteFrameState *sprite);
void update_wrapped_texture_scroll(WrappedTextureScrollBody *scroll_state);
s32 is_selectable_menu_target(ActorRecord *actor);
void create_arcing_sprite_with_trail(ObjectNodeHeader *owner, u16 *launch_flags, SpritePartCommand *sprite_source,
                                     SpritePartCommand *tail);

extern ActorRecord *screen_effect_target[];
s32 draw_linked_five_point_sprites(struct FivePointEffectBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);
s32 draw_linked_quad_chain(PulsingTileSpriteBody *node_payload, ObjectPosition *position, SpriteFrameState *sprite);
void draw_projected_quad_with_depth_bias(PulsingTileSpriteBody *unused, ObjectPosition *position,
                                         SpriteFrameState *sprite, s16 depth_bias);
s32 draw_shaded_quad_chain(OrbitingColorParticleBody *first_particle, ObjectPosition *position,
                           SpriteFrameState *sprite);

struct StripScreenPoint;
void draw_textured_ellipse_segments(struct StripScreenPoint *position, DungeonParameters *parameters,
                                    u32 *ordering_entry, s32 blend_mode);
void update_blinking_sprite_flash(BlinkingFlashBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_five_point_effect(FivePointEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void draw_shaded_vertical_quad(OrbitingColorParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite,
                               s32 unused_draw_value);
void update_orbiting_color_particle(OrbitingColorParticleBody *body, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void update_arcing_effect(ArcingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void attenuate_effect_scale_and_brightness(AttenuatingTrailBody *body, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite);
void update_item_target_marker(ItemTargetMarkerBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_pulsing_sprite_color(PulsingTileSpriteBody *effect, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite);

#endif
