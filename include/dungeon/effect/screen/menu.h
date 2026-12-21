/* Complete resident-engine cohort contract. Review pending. */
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

/* Allocated by create_timed_model_effect; update_arcing_effect advances its phase and arc. */
typedef struct ArcingEffectBody {
    struct ObjectNodeHeader *source_node;
    struct ObjectNodeHeader *target_node;
    u16 *launch_flags;
    SpritePartCommand *trail_source;
    u8 pad_10[0x10];
    s16 phase;
    u8 pad_22[0x4];
    s16 arc_steps;
    u16 unk_28;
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


/* POLY_FT4 packet view preserving word, halfword and seam-byte operations. */
typedef struct SpritePartQuad {
    struct { u8 addr[3], length; } tag;
    s32 color;
    struct {
        s32 xy; /* packed screen x (low) and y (high) */
        /* UNION: draw_transformed_sprite_parts writes each vertex uv pair of the packet it takes from the
         cursor as one halfword and then exchanges the u and v bytes of the same packet's vertices. */
        union { s16 pair; struct { u8 u, v; u16 attr; } bytes; } uv;
    } vertex[4];
} SpritePartQuad;

/* Wrapped VRAM scroll state stored after the object-node header. */
typedef struct WrappedTextureScrollBody {
    u8 pad_00[2];
    u16 scroll_offset;
    u8 pad_04[8];
    u16 scroll_step;
} WrappedTextureScrollBody;

/* Three channel enables packed by the tile-marker creator. */
typedef struct PulsingTileSpriteBody {
    /* PAD: Bytes 0x00-0x2F keep the body layout. No use after node clearing in source or traces. */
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
    u16 counter;
    s16 mode;
    Fixed1616 target_x;
    Fixed1616 target_y;
    s16 radius;
    u8 pad_1E[2];
    s16 height_bias;
    u8 pad_22[2];
    u16 spin_phase;
    u8 pad_26[2];
    ObjectNodeHeader *leader;
    struct DungeonItemEntry *selection_data;
} ItemTargetMarkerBody;

/* Texture bounds, segment count and vertex colors for draw_textured_ellipse. */
typedef struct DungeonParameters {
    u8 pad0[4];
    u16 flags;
    u16 texture;
    u8 x0;
    u8 y0;
    u8 x1;
    u8 y1;
    u8 x2;
    u8 y2;
    u16 count;
    SpriteColor center_color;
    SpriteColor outer_color;
} DungeonParameters;

extern DungeonParameters shared_effect_ellipse_parameters;
extern DungeonParameters wave_projectile_ellipse_parameters;
extern DungeonParameters pulsing_bolt_ellipse_parameters;
extern DungeonParameters pulsing_orb_ellipse_parameters;
extern DungeonParameters brightening_effect_ellipse_parameters;

/* Flat line with two packed endpoints. The renderer adjusts both Y halves on the second page. */
typedef struct ScreenLinePacket {
    GpuLinkTag tag;
    SpriteColor color;
    GpuRectBuffer endpoints;
} ScreenLinePacket;

/* Growing five-point effect and the state it uses to emit orbiting particles. */
typedef struct FivePointEffectBody {
    u8 pad_00[0xC];
    /* Inline sprite beginning at +0x0C. Its tile fields overlap the radii at +0x30. */
    u8 animation_header[0xC];
    SpriteColor initial_color;
    u8 pad_1C[0xC];
    s16 scale_x;
    s16 scale_y;
    u8 pad_2C[4];
    s16 point_radii[5];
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
    s32 (*unk_60)();
    u16 phase_timer;
} FivePointEffectBody;

/* Particle orbit center, color target and fade state. */
typedef struct OrbitingColorParticleBody {
    SpriteColor target_color;
    u16 center_x;
    u16 center_y;
    s16 origin_z;
    u8 pad0a[0x3E];
    s16 shift;
    s16 mode;
    s16 count;
    s16 angle;
    u16 vertical_extent;
    u8 pad52[6];
    u16 angle_step;
} OrbitingColorParticleBody;

void update_familiar_selection_marker(FamiliarMarkerWork *state, ObjectPosition *position_arg, SpriteFrameState *marker_arg);
void update_wrapped_texture_scroll(WrappedTextureScrollBody *scroll_state);
s32 is_selectable_menu_target(ActorRecord *object);
void create_timed_model_effect(ObjectNodeHeader *owner, u16 *context, SpritePartCommand *child, SpritePartCommand *tail);

ObjectNodeHeader *allocate_flagged_object_node(int flags);
extern void *screen_effect_target[];
s32 draw_linked_menu_sprites(u8 *buffer, ObjectPosition *position, SpriteFrameState *data);
s32 draw_linked_quad_chain(PulsingTileSpriteBody *node_payload, ObjectPosition *position, SpriteFrameState *sprite);
void draw_projected_quad_with_depth_bias(PulsingTileSpriteBody *unused, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
s32 draw_shaded_quad_chain(OrbitingColorParticleBody *initial_state, ObjectPosition *context, SpriteFrameState *data);

struct StripScreenPoint;
void draw_textured_ellipse_segments(struct StripScreenPoint *position, DungeonParameters *parameters, s32 draw_order, s32 blend_mode);
void update_blinking_sprite_flash(BlinkingFlashBody *state, ObjectPosition *unused, SpriteFrameState *primitive);
void update_five_point_effect(FivePointEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void draw_shaded_vertical_quad(OrbitingColorParticleBody *object, ObjectPosition *position, SpriteFrameState *appearance, s32 unused_draw_value);
void update_orbiting_color_particle(OrbitingColorParticleBody *state, ObjectPosition *output, SpriteFrameState *interp);
void update_arcing_effect(ArcingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
void attenuate_effect_scale_and_brightness(AttenuatingTrailBody *effect, ObjectPosition *unused, SpriteFrameState *sprite);
void update_item_target_marker(ItemTargetMarkerBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_pulsing_sprite_color(PulsingTileSpriteBody *effect, ObjectPosition *unused, SpriteFrameState *sprite);

#endif
